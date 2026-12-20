#include "logging.h"

logging::logging()
{
    curTime = {0};
    my_date_time = NULL;
}

std::string logging::valtostr(double temp, double hum)
{
    std::stringstream txt;
    txt << std::setprecision(3) << temp << "°C, " << hum << "%;";
    return txt.str();
}

void logging::logmessage(std::string msg)
{
    gettimeofday(&curTime, NULL);
	my_date_time = localtime(&curTime.tv_sec);
    if(my_date_time==NULL)
        return;
    // Put your timeout handler code in here
    printf("%d.%d.%d %d:%d:%d: %s\n", 
        my_date_time->tm_mday, my_date_time->tm_mon, my_date_time->tm_year, 
        my_date_time->tm_hour, my_date_time->tm_min, my_date_time->tm_sec,
        msg.c_str());
}
