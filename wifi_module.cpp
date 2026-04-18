#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include "config.h"
#include <esp_task_wdt.h>

WiFiManager wm;
unsigned long captive_start = 0;
bool portal_active = false;

void wifi_init() {
  wm.setConfigPortalTimeout(300);
  if (!wm.autoConnect("ESP32CAM_Timelapse")) {
    Serial.println("Falha WiFi. Reiniciando...");
    delay(3000);
    ESP.restart();
  }
  Serial.println("WiFi Conectado!");
}

bool wifi_connected() {
  return WiFi.status() == WL_CONNECTED;
}

void wifi_loop() {
  if (wifi_connected()) return;

  if (!portal_active) {
    Serial.println("Reconectando WiFi...");
    WiFi.reconnect();
    
    unsigned long start = millis();
    while(millis() - start < 5000) {
        if(wifi_connected()) return;
        esp_task_wdt_reset();
        delay(100);
    }

    if (!wifi_connected()) {
      portal_active = true;
      captive_start = millis();
      wm.startConfigPortal("ESP32CAM_Timelapse");
    }
  }

  if (portal_active) {
    wm.process();
    if (millis() - captive_start > captive_timeout) {
      wm.stopConfigPortal();
      ESP.restart();
    }
  }
}