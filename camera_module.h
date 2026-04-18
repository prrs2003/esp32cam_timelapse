#ifndef CAMERA_MODULE_H
#define CAMERA_MODULE_H

#include <Arduino.h>
#include "esp_camera.h" // <-- Faltava esta linha!

void camera_init();
camera_fb_t* camera_capture_with_timestamp(String timestamp);
int camera_check_brightness();

#endif