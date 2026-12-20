#include "ble_timer.h"

void ble_timer::callback(struct btstack_timer_source *ts) {
    if(callback_content != nullptr)
        callback_content();

    // Restart timer
    if(enabled)
    {
        btstack_run_loop_set_timer(&source, interval);
        btstack_run_loop_add_timer(&source);
    }
}

void ble_timer::callback_trampoline(struct btstack_timer_source *ts)
{
    ble_timer *timer = static_cast<ble_timer *>(ts->context);
    timer->callback(ts);
}

ble_timer::ble_timer()
{
    enabled = false;
    source = {};
    interval = 1000;
    callback_content = nullptr;
}

int ble_timer::enable()
{
    if(enabled)
        return ERROR_CODE_SUCCESS;
    if(source.timeout==0)
        return ERROR_CODE_UNSPECIFIED_ERROR;
    source.context = this;
    source.process = &callback_trampoline;
    btstack_run_loop_set_timer(&source, interval);
    btstack_run_loop_add_timer(&source);
    enabled = true;
    return ERROR_CODE_SUCCESS;
}

void ble_timer::disable()
{
    if(!enabled)
        return;
    btstack_run_loop_remove_timer(&source);
    enabled = false;
}

void ble_timer::set_default_callback()
{
    callback_content = nullptr;
}

void ble_timer::set_callback(void (*new_cb)())
{
    callback_content = new_cb;
}

void ble_timer::set_interval(uint32_t new_interval)
{
    this->disable();
    btstack_run_loop_set_timer(&source, new_interval);
    this->interval = new_interval;
    enable();
}