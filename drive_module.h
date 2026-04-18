#ifndef DRIVE_MODULE_H
#define DRIVE_MODULE_H
#include "esp_camera.h"

bool drive_send(camera_fb_t *fb, String filename);

#endif