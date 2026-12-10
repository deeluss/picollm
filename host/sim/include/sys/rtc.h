#include <stdint.h>
extern int sim_hour, sim_min;
#define rtc_Hours ((uint8_t)sim_hour)
#define rtc_Minutes ((uint8_t)sim_min)
