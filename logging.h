#ifndef LOGGING
#define LOGGING
//includes
#include <stdio.h>
#include "time.h"
#include "sys/time.h"
#include <sstream>
#include <iomanip>

class logging
{
private:
    timeval curTime;
    tm *my_date_time;
public:
    logging();
    //form string from temperature and humidity values
    std::string valtostr(double temp, double hum);
    //output a log message to stdout
    void logmessage(std::string msg);
};
#endif