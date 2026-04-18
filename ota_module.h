#ifndef OTA_MODULE_H
#define OTA_MODULE_H

#include <Arduino.h>
#include <ArduinoOTA.h>

// Inicializa o serviço OTA
void ota_init();

// Verifica requisições de atualização (deve ficar no loop)
void ota_loop();

#endif