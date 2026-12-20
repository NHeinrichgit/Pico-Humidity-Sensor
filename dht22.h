#ifndef DHT22_H
#define DHT22_H

#include "pico/types.h"
#include <stdio.h>
#include "hardware/gpio.h"
#include "pico/stdlib.h"

#define SEN_PIN 28

class DHT{
public:
    void dht22_init(uint pin);
    bool dht22_read(uint pin, int16_t *temperature_centi_c, uint16_t *humidity_centi_percent);
};

#endif
