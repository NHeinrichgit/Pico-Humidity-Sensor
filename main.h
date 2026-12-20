#ifndef MAIN
#define MAIN
//pico includes
//custom includes
#include "dht22.h"
#include "logging.h"
#include "ble_func.h"
//constants
#define ONE_SECOND 1000
#define ONE_MINUTE 60000
#define LED_PIN 25
//globals

//functions
void init();
int main();
#endif