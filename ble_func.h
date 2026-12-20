#ifndef BLE_FUNC
#define BLE_FUNC

#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "btstack.h"
#include "btstack_config.h"
#include "pico/types.h"
#include "humidity_sensor.h"

#include "logging.h"
#include "dht22.h"
#include "ble_timer.h"

#define GAP_FLAGS_LE_GENERAL_DISCOVERABLE  0x02
#define GAP_FLAGS_BR_EDR_NOT_SUPPORTED     0x04
#define APP_AD_FLAGS \
    (GAP_FLAGS_LE_GENERAL_DISCOVERABLE | GAP_FLAGS_BR_EDR_NOT_SUPPORTED)

extern int16_t temp_centi_c;
extern uint16_t humidity_centi_percent;
/* BLE (Bluetooth Low Energy) GAP (Generic Access Profile) advertisement payload:
 * flags, device name, and the 16-bit UUID (Universally Unique Identifier) for
 * the advertised service.
 */
static uint8_t adv_data[] = {
    // Flags general discoverable
    0x02, BLUETOOTH_DATA_TYPE_FLAGS, APP_AD_FLAGS,
    // Name
    0x0C, BLUETOOTH_DATA_TYPE_COMPLETE_LOCAL_NAME, 'P', 'i', 'c', 'o', ' ', 'S', 'e', 'n', 's', 'o', 'r', 
    0x03, BLUETOOTH_DATA_TYPE_COMPLETE_LIST_OF_16_BIT_SERVICE_CLASS_UUIDS, 0x1a, 0x18,
};
static const uint8_t adv_data_len = sizeof(adv_data);

class ble_func{
public:
    ble_func(DHT&, logging&);
    void ble_init();
    void ble_deinit();
    void start();
    void stop();
    bool is_running();
    ble_timer& get_timer();
    void request_can_send_now_event();
private:
    logging Log;
    DHT dht;
    ble_timer timer;
    btstack_packet_callback_registration_t hci_event_callback_registration; // HCI callback registration.
    hci_con_handle_t connection_handle;
    bool running;
    bool le_temp_notification_enabled;
    bool le_hum_notification_enabled;
    static ble_func* callback_target_;

    static uint16_t read_trampoline(
        hci_con_handle_t, uint16_t, uint16_t, uint8_t*, uint16_t);
    uint16_t att_read_callback(hci_con_handle_t con_handle, uint16_t attribute_handle, uint16_t offset, uint8_t * buffer, uint16_t buffer_size);
    
    static int write_trampoline(
        hci_con_handle_t, uint16_t, uint16_t, uint16_t, uint8_t*, uint16_t);
    int att_write_callback(hci_con_handle_t con_handle, uint16_t attribute_handle, uint16_t transaction_mode, uint16_t offset, uint8_t *buffer, uint16_t buffer_size);
    
    static void packet_trampoline(
        uint8_t, uint16_t, uint8_t*, uint16_t);
    void packet_handler(uint8_t packet_type, uint16_t channel, uint8_t *packet, uint16_t size);
};
#endif