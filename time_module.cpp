#include "time_module.h"
#include "config.h"
#include <time.h>

void time_init() {
  configTime(gmt_offset_sec, daylight_offset_sec, ntp_server);
  
  struct tm timeinfo;
  int retry = 0;
  while(!getLocalTime(&timeinfo) && retry < 10){
    delay(500);
    retry++;
  }
}

String time_get_timestamp() {
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)){
    return "00000000_000000";
  }
  char timeStringBuff[20];
  strftime(timeStringBuff, sizeof(timeStringBuff), "%Y%m%d_%H%M%S", &timeinfo);
  return String(timeStringBuff);
}