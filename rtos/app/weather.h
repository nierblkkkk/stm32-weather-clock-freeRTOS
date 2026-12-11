#ifndef _WEATHER_H_
#define _WEATHER_H_
#include <stdbool.h>
#include <stdint.h>

typedef struct
{
	char city[32];
	char loaction[128];
	char weather[16];	//text
	int weather_code;
	float temperature;
} weather_info_t;

bool parse_Seniverse_Response(const char *response, weather_info_t *info);



#endif
