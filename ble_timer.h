#ifndef BLE_TIMER
#define BLE_TIMER
#include "btstack.h"

class ble_timer
{
public:
    ble_timer();
    int enable();
    void disable();
    void set_default_callback();
    void set_callback(void (*callback)());
    void set_interval(uint32_t new_interval);
private:
    bool enabled;
    btstack_timer_source_t source;
    uint32_t interval;

    void callback(struct btstack_timer_source *ts);
    static void callback_trampoline(struct btstack_timer_source *ts);
    void (*callback_content)();
};

#endif