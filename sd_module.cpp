#include "sd_module.h"
#include "config.h"

bool sd_init() {
  // OBRIGATÓRIO PARA ESP32-CAM: 'true' ativa o modo 1-bit.
  // Isso libera o pino 4 e evita conflito com a câmera/flash.
  if (!SD_MMC.begin("/sdcard", true)) { 
    Serial.println("SD: Falha na montagem (Modo 1-bit)");
    return false;
  }
  
  uint8_t cardType = SD_MMC.cardType();
  if (cardType == CARD_NONE) {
    Serial.println("SD: Nenhum cartao.");
    return false;
  }

  Serial.printf("SD: Montado (1-bit). Tamanho: %lluMB\n", SD_MMC.totalBytes() / (1024 * 1024));
  return true;
}

void sd_log(String timestamp, String action, String status) {
  if (SD_MMC.cardType() == CARD_NONE) return;

  File file = SD_MMC.open(SD_LOG_FILE, FILE_APPEND);
  if (!file) return;

  String logLine = "[" + timestamp + "] | " + action + " | " + status;
  file.println(logLine);
  file.close();
}