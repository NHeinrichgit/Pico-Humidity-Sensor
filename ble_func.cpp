#include "ble_func.h"
#include <string>

ble_func* ble_func::callback_target_ = nullptr;

ble_func::ble_func(DHT& dht, logging& log)
{
    Log = log;
    dht = dht;
    hci_event_callback_registration = {}; // HCI callback registration.
    connection_handle = {};
    le_hum_notification_enabled = false;
    le_temp_notification_enabled = false;
}

void ble_func::ble_init()
{
    // Initialize the Pico W's CYW43 wireless chip/driver used by Bluetooth.
    cyw43_arch_init();
    // L2CAP (Logical Link Control and Adaptation Protocol) carries/multiplexes
    // higher-level Bluetooth protocols such as ATT.
    l2cap_init();
    // SM (Security Manager) sets up BLE pairing and link-security procedures.
    sm_init();
    // ATT (Attribute Protocol) server uses the GATT profile and the callbacks
    // above to serve client reads and writes.
    callback_target_ = this;
    att_server_init(profile_data, read_trampoline, write_trampoline);
    // Register for HCI (Host Controller Interface) events from the controller.
    hci_event_callback_registration.callback = &packet_trampoline;
    hci_add_event_handler(&hci_event_callback_registration);
    // Also deliver ATT-server packets/events to the shared packet callback.
    att_server_register_packet_handler(packet_trampoline);
}

void ble_func::ble_deinit()
{
    // Tear down BLE services and the CYW43 driver before restart.
    att_server_deinit();

    sm_deinit();
    l2cap_deinit();

    cyw43_arch_deinit();
}

void ble_func::start()
{
    // Turn on the Bluetooth controller so the host stack can communicate with it.
    hci_power_control(HCI_POWER_ON);
    Log.logmessage("turned on HCI");
}

void ble_func::stop()
{

}

bool ble_func::is_running()
{
    return running;
}

ble_timer& ble_func::get_timer()
{
    return timer;
}

uint16_t ble_func::read_trampoline(
    hci_con_handle_t con, uint16_t attr, uint16_t offset,
    uint8_t* buffer, uint16_t size)
{
    assert(callback_target_ != nullptr);
    return callback_target_->att_read_callback(con, attr, offset, buffer, size);
}

// ATT (Attribute Protocol) read callback: supplies bytes when a BLE client reads
// a GATT (Generic Attribute Profile) attribute; the return value is the number
// of bytes provided.
uint16_t ble_func::att_read_callback(hci_con_handle_t con_handle, uint16_t attribute_handle, uint16_t offset, uint8_t * buffer, uint16_t buffer_size)
{
    // es ist egal über welche verbindung die anfrage kam, 
    // alle clients werden hier gleich behandelt
    UNUSED(con_handle);
    // das gefragte attribut ist der Temperaturwert
    if(attribute_handle==ATT_CHARACTERISTIC_ORG_BLUETOOTH_CHARACTERISTIC_TEMPERATURE_01_VALUE_HANDLE)
    {
        uint8_t temp_arr[sizeof(temp_centi_c)];
        little_endian_store_16(temp_arr, 0, static_cast<uint16_t>(temp_centi_c));
        // schick den Temperaturwert an den Client
        return att_read_callback_handle_blob(temp_arr, sizeof(temp_arr), offset, buffer, buffer_size);
    }
    else if(attribute_handle==ATT_CHARACTERISTIC_ORG_BLUETOOTH_CHARACTERISTIC_HUMIDITY_01_VALUE_HANDLE)
    {
        uint8_t humid_arr[sizeof(humidity_centi_percent)];
        little_endian_store_16(humid_arr, 0, humidity_centi_percent);
        // schick den Feuchtigkeitswert an den Client
        return att_read_callback_handle_blob(humid_arr, sizeof(humid_arr), offset, buffer, buffer_size);
    }
    return ERROR_CODE_SUCCESS;
}

int ble_func::write_trampoline(
    hci_con_handle_t con, uint16_t attr, uint16_t transaction_mode, 
    uint16_t offset, uint8_t *buffer, uint16_t size)
{
    assert(callback_target_ != nullptr);
    return callback_target_->att_write_callback(con, attr, offset, transaction_mode, buffer, size);
}

// ATT write callback: handles data a BLE client writes to a GATT attribute
// and returns an ATT status/error code.
int ble_func::att_write_callback(hci_con_handle_t con_handle, uint16_t attribute_handle, uint16_t transaction_mode, uint16_t offset, uint8_t *buffer, uint16_t buffer_size)
{
    UNUSED(transaction_mode);
    UNUSED(offset);
    UNUSED(buffer_size);

    if (attribute_handle != ATT_CHARACTERISTIC_ORG_BLUETOOTH_CHARACTERISTIC_TEMPERATURE_01_CLIENT_CONFIGURATION_HANDLE
        && attribute_handle != ATT_CHARACTERISTIC_ORG_BLUETOOTH_CHARACTERISTIC_HUMIDITY_01_CLIENT_CONFIGURATION_HANDLE)
        return ERROR_CODE_COMMAND_DISALLOWED;

    //enable temperature notifications
    if (attribute_handle == ATT_CHARACTERISTIC_ORG_BLUETOOTH_CHARACTERISTIC_TEMPERATURE_01_CLIENT_CONFIGURATION_HANDLE)
    {
        // Decode the 16-bit CCCD value and retain the notification setting.
        le_temp_notification_enabled = little_endian_read_16(buffer, 0) == GATT_CLIENT_CHARACTERISTICS_CONFIGURATION_NOTIFICATION;
        connection_handle = con_handle;
    }
    //enable humidity notifications
    else if(attribute_handle == ATT_CHARACTERISTIC_ORG_BLUETOOTH_CHARACTERISTIC_HUMIDITY_01_CLIENT_CONFIGURATION_HANDLE)
    {
        // Decode the 16-bit CCCD value and retain the notification setting.
        le_hum_notification_enabled = little_endian_read_16(buffer, 0) == GATT_CLIENT_CHARACTERISTICS_CONFIGURATION_NOTIFICATION;
        connection_handle = con_handle;
    }

    if (le_hum_notification_enabled||le_temp_notification_enabled)
    {
        att_server_request_can_send_now_event(con_handle);
    }

    return ERROR_CODE_SUCCESS;
}

void ble_func::packet_trampoline(uint8_t packet_type, uint16_t channel, uint8_t *packet, uint16_t size)
{
    assert(callback_target_ != nullptr);
    return callback_target_->packet_handler(packet_type, channel, packet, size);
}

// Shared packet callback: receives HCI (Host Controller Interface) events and
// packets delivered by the ATT server; dispatches them by packet type.
void ble_func::packet_handler(uint8_t packet_type, uint16_t channel, uint8_t *packet, uint16_t size)
{
    UNUSED(size);
    UNUSED(channel);
    bd_addr_t local_addr;

    if (packet_type != HCI_EVENT_PACKET) return;

    //unterscheide zwischen verschiedenen events
    uint8_t event_type = hci_event_packet_get_type(packet);
    switch(event_type)
    {
        case BTSTACK_EVENT_STATE:
        {// Start advertising only after BTstack reaches the working state.
            if (btstack_event_state_get_state(packet) != HCI_STATE_WORKING) return;
            gap_local_bd_addr(local_addr);
            Log.logmessage(std::string("BTstack up and running on ") + bd_addr_to_str(local_addr) + ".");

            // Configure connectable undirected advertisements every 500 ms.
            uint16_t adv_int_min = 800; // 800 * 0.625 ms.
            uint16_t adv_int_max = 800;
            uint8_t adv_type = 0;       // Connectable and scannable undirected.
            bd_addr_t null_addr;
            memset(null_addr, 0, 6);    // No directed peer address is being used.
            gap_advertisements_set_params(adv_int_min, adv_int_max, adv_type, 0, null_addr, 0x07, 0x00);
            assert(adv_data_len <= 31); // Advertising payloads are limited to 31 bytes.
            gap_advertisements_set_data(adv_data_len, (uint8_t*) adv_data);
            gap_advertisements_enable(1); // Start advertising.
            Log.logmessage("BLE advertising enabled; waiting for a connection");

            // Publish an initial sensor sample.
            dht.dht22_read(SEN_PIN, &temp_centi_c, &humidity_centi_percent);

            break;
        }
        case ATT_EVENT_CAN_SEND_NOW:
        {//wir dürfen was an den client senden juhu
            if(le_hum_notification_enabled)
            {
                uint8_t humid_arr[sizeof(humidity_centi_percent)];
                little_endian_store_16(humid_arr, 0, humidity_centi_percent);
                // schick den Temperaturwert an den Client
                att_server_notify(connection_handle, ATT_CHARACTERISTIC_ORG_BLUETOOTH_CHARACTERISTIC_HUMIDITY_01_VALUE_HANDLE, humid_arr,sizeof(humid_arr));
            }
            if(le_temp_notification_enabled)
            {
                uint8_t temp_arr[sizeof(temp_centi_c)];
                little_endian_store_16(temp_arr, 0, static_cast<uint16_t>(temp_centi_c));
                // schick den Temperaturwert an den Client
                att_server_notify(connection_handle, ATT_CHARACTERISTIC_ORG_BLUETOOTH_CHARACTERISTIC_TEMPERATURE_01_VALUE_HANDLE,temp_arr,sizeof(temp_arr));
            }
            break;
        }
        case HCI_EVENT_DISCONNECTION_COMPLETE:
        {// There is no longer a connection to notify.
            le_temp_notification_enabled = 0;
            le_hum_notification_enabled = 0;
            {
                uint8_t status = hci_event_disconnection_complete_get_status(packet);
                uint8_t reason = hci_event_disconnection_complete_get_reason(packet);
                Log.logmessage("BLE disconnection: status=" + std::to_string(status)
                               + ", reason=" + std::to_string(reason));
                if (status == ERROR_CODE_SUCCESS) {
                    gap_advertisements_enable(1);
                    Log.logmessage("Advertising restarted");
                }
            }
            break;
        }
        case HCI_EVENT_LE_META:
        {
            if (hci_event_le_meta_get_subevent_code(packet) ==
            HCI_SUBEVENT_LE_CONNECTION_COMPLETE) {
                uint8_t status = hci_subevent_le_connection_complete_get_status(packet);
                if (status == ERROR_CODE_SUCCESS) {
                    connection_handle =
                        hci_subevent_le_connection_complete_get_connection_handle(packet);
                    Log.logmessage("BLE connected: handle="
                                   + std::to_string(connection_handle));
                } else {
                    Log.logmessage("BLE connection failed: status="
                                   + std::to_string(status));
                }
            }
            break;
        }
        default:
        //not a supported event
        break;
    }
}

void ble_func::request_can_send_now_event()
{
    att_server_request_can_send_now_event(connection_handle);
}