//HCI -> kommt von der Bluetooth hardware (dem controller), 
// geht an btstack (den host). HCI sind nur events, sprich 
// benachrichtigung dass was passiert ist

//ATT -> der att-server verwaltet die attribute/eigenschaften
// von einer bluetooth verbindung.
// der att server kann auch events an den host schicken, das ist dann
// ähnlich wie die hci events

#include "main.h"

int16_t temp_centi_c = 0;
uint16_t humidity_centi_percent = 0;

logging Log;
DHT dht;
ble_func ble(dht, Log);

void init() {
    stdio_init_all();

    // DHT22 is the digital humidity-and-temperature sensor used by this project.
    dht.dht22_init(SEN_PIN);
    
    ble.ble_init();
}

static void bt_callback() {
    static uint count = 0;
    count++;

    // Invert the led
    static int led_on = true;
    led_on = !led_on;
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, led_on);

    //alter the values bcs i dont have a sensor right now
    temp_centi_c += 1;
    humidity_centi_percent += 1;
    //every ten seconds read the temperature
    if(count%5==0)
    {
        if (dht.dht22_read(SEN_PIN, &temp_centi_c, &humidity_centi_percent)) 
        {
            Log.logmessage(Log.valtostr(
                static_cast<double>(temp_centi_c) / 100.0,
                static_cast<double>(humidity_centi_percent) / 100.0));
        } 
        else 
        {
            Log.logmessage("DHT22 read failed");
        }
        ble.request_can_send_now_event();
    }
}

int main()
{
    init();
    ble.start();
    ble.get_timer().set_interval(ONE_SECOND);
    ble.get_timer().set_callback(&bt_callback);
    ble.get_timer().enable();

    Log.logmessage("started monitoring");

    while (true) {
        async_context_poll(cyw43_arch_async_context());
        async_context_wait_for_work_until(cyw43_arch_async_context(), at_the_end_of_time);
        sleep_ms(10);
    }
    ble.stop();
    ble.ble_deinit();
}