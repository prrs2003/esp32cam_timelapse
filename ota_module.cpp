#include "ota_module.h"

void ota_init() {
  // Define um nome para o dispositivo na rede (ex: porta Arduino IDE)
  ArduinoOTA.setHostname("esp32cam-timelapse-v1.4");

  // Opcional: Senha para permitir a gravação
  // ArduinoOTA.setPassword("admin123");

  ArduinoOTA
    .onStart([]() {
      String type;
      if (ArduinoOTA.getCommand() == U_FLASH)
        type = "sketch";
      else // U_SPIFFS
        type = "filesystem";

      // NOTE: se estiver usando SPIFFS, use SPIFFS.end() aqui
      Serial.println("Iniciando atualização OTA (" + type + ")...");
    })
    .onEnd([]() {
      Serial.println("\nFim da atualização OTA.");
    })
    .onProgress([](unsigned int progress, unsigned int total) {
      Serial.printf("Progresso: %u%%\r", (progress / (total / 100)));
    })
    .onError([](ota_error_t error) {
      Serial.printf("Erro OTA[%u]: ", error);
      if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
      else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
      else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
      else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
      else if (error == OTA_END_ERROR) Serial.println("End Failed");
    });

  ArduinoOTA.begin();
  Serial.println("Serviço OTA iniciado.");
}

void ota_loop() {
  ArduinoOTA.handle();
}