#include "dht22.h"

namespace {

bool wait_for_level(uint pin, bool level, uint32_t timeout_us) {
    const uint32_t start = time_us_32();
    while (gpio_get(pin) != level) {
        if (time_us_32() - start >= timeout_us) {
            return false;
        }
        tight_loop_contents();
    }
    return true;
}

} // namespace

void DHT::dht22_init(uint pin) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
    gpio_pull_up(pin);
}

bool DHT::dht22_read(uint pin, int16_t *temperature_centi_c, uint16_t *humidity_centi_percent) {
    if (temperature_centi_c == nullptr || humidity_centi_percent == nullptr) 
        return false;

    gpio_set_dir(pin, GPIO_OUT);
    gpio_put(pin, 0);
    busy_wait_us_32(1200);
    gpio_set_dir(pin, GPIO_IN);

    if (!wait_for_level(pin, false, 100) ||
        !wait_for_level(pin, true, 100) ||
        !wait_for_level(pin, false, 100)) 
            return false;

    uint8_t data[5] = {};
    for (unsigned int bit = 0; bit < 40; ++bit) {
        if (!wait_for_level(pin, true, 100))
            return false;
        const uint32_t pulse_start = time_us_32();
        if (!wait_for_level(pin, false, 100)) 
            return false;

        data[bit / 8] <<= 1;
        if (time_us_32() - pulse_start > 40) {
            data[bit / 8] |= 1;
        }
    }

    const uint8_t checksum =
        static_cast<uint8_t>(data[0] + data[1] + data[2] + data[3]);
    if (checksum != data[4])
        return false;

    const uint16_t raw_humidity =
        (static_cast<uint16_t>(data[0]) << 8) | data[1];
    const uint16_t raw_temperature =
        (static_cast<uint16_t>(data[2] & 0x7f) << 8) | data[3];

    if (raw_humidity > 1000 || raw_temperature > 800) {
        return false;
    }

    const int16_t temperature_tenths =
        (data[2] & 0x80) ? -static_cast<int16_t>(raw_temperature)
                         : static_cast<int16_t>(raw_temperature);
    *humidity_centi_percent = static_cast<uint16_t>(raw_humidity * 10);
    *temperature_centi_c = static_cast<int16_t>(temperature_tenths * 10);
    return true;
}
