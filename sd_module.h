#ifndef SD_MODULE_H
#define SD_MODULE_H

#include <Arduino.h>
#include "FS.h"
#include "SD_MMC.h"

bool sd_init();
void sd_log(String timestamp, String action, String status);

#endif