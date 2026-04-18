#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "base64.h"
#include "config.h"
#include "drive_module.h"
#include <esp_task_wdt.h>

bool drive_send(camera_fb_t *fb, String filename) {
  esp_task_wdt_reset();

  size_t required_memory = fb->len * 1.4; 
  if (ESP.getFreeHeap() < required_memory && !psramFound()) {
    Serial.println("ERRO: Memoria insuficiente.");
    return false;
  }

  HTTPClient http;
  http.setTimeout(45000); 

  String url = "https://script.google.com/macros/s/";
  url += google_script_id;
  url += "/exec?filename=" + filename;
  
  http.begin(url);
  http.addHeader("Content-Type", "text/plain");

  esp_task_wdt_reset();
  
  // Codificação Base64 (Pesado)
  String encoded = base64::encode(fb->buf, fb->len);
  
  esp_task_wdt_reset();
  
  int httpCode = http.POST(encoded);
  encoded = ""; // Libera RAM
  
  esp_task_wdt_reset();

  String response = "";
  if (httpCode > 0) {
    response = http.getString();
  } else {
    Serial.printf("HTTP Erro: %s\n", http.errorToString(httpCode).c_str());
  }
  http.end();

  if (httpCode == 200 || httpCode == 302) {
    if(response.indexOf("Sucesso") >= 0 || response.length() > 0) {
        return true;
    }
  }
  return false;
}