#ifndef WEBCAM_MODULE_H
#define WEBCAM_MODULE_H

#include <Arduino.h>
#include "esp_camera.h"
#include "esp_http_server.h"

// Definição dos tipos de Callback para comunicação com o arquivo principal
typedef void (*ToggleCallback)();
typedef bool (*CheckModeCallback)();

void web_server_init(ToggleCallback toggle_cb, CheckModeCallback mode_cb);

#endif