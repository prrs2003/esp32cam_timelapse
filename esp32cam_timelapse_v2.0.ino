#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "camera_module.h"
#include "wifi_module.h"
#include "drive_module.h"
#include "time_module.h"
#include "flash_module.h"
#include "sd_module.h"
#include "webcam_module.h"
#include <esp_task_wdt.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// --- ESTADOS DO SISTEMA ---
enum SystemMode {
  MODE_TIMELAPSE,
  MODE_WEBCAM
};
SystemMode current_mode = MODE_TIMELAPSE;

// --- VARIÁVEIS DE CONTROLE ---
unsigned long last_photo = 0;
unsigned long interval_ms = photo_interval_minutes * 60000UL;
int sequence = 1;
bool sd_available = false;

// --- CALLBACKS PARA O SERVIDOR WEB ---
// O servidor web chama esta função para saber em qual modo estamos
bool check_current_mode() {
  return (current_mode == MODE_WEBCAM);
}

// O servidor web chama esta função quando o botão na página é clicado
void toggle_system_mode() {
  if (current_mode == MODE_TIMELAPSE) {
    current_mode = MODE_WEBCAM;
    Serial.println("\n>>> MUDANDO PARA MODO WEBCAM (Via Web) <<<");
    if(sd_available) sd_log(time_get_timestamp(), "SISTEMA", "MODO_WEBCAM");
    flash_blink(3, 50);
  } else {
    current_mode = MODE_TIMELAPSE;
    Serial.println("\n>>> MUDANDO PARA MODO TIMELAPSE (Via Web) <<<");
    if(sd_available) sd_log(time_get_timestamp(), "SISTEMA", "MODO_TIMELAPSE");
    flash_blink(1, 500);
    last_photo = millis(); // Reseta o timer do timelapse
  }
}

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  
  Serial.begin(115200);
  Serial.println("--- ESP32-CAM AI-Thinker v2.0 (Web Toggle) ---");

  setCpuFrequencyMhz(240);

  #if ESP_ARDUINO_VERSION_MAJOR >= 3
    esp_task_wdt_config_t wdt_config = {
        .timeout_ms = WDT_TIMEOUT_SECONDS * 1000,
        .idle_core_mask = (1 << 0) | (1 << 1),
        .trigger_panic = true
    };
    if (esp_task_wdt_reconfigure(&wdt_config) != ESP_OK) {
        esp_task_wdt_init(&wdt_config);
    }
    esp_task_wdt_add(NULL);
  #else
    esp_task_wdt_init(WDT_TIMEOUT_SECONDS, true);
    esp_task_wdt_add(NULL);
  #endif

  pinMode(32, OUTPUT);
  digitalWrite(32, HIGH); delay(100); 
  digitalWrite(32, LOW);  delay(100); 

  pinMode(4, OUTPUT); 
  digitalWrite(4, LOW);

  Serial.println("Iniciando Camera...");
  camera_init();
  
  Serial.println("Iniciando SD...");
  sd_available = sd_init();
  
  flash_init();
  wifi_init();

  if (wifi_connected()) {
    time_init();
    if(sd_available) {
      String ts = time_get_timestamp();
      sd_log(ts, "SISTEMA", "BOOT_V2.0_WEB_TOGGLE");
    }
    
    // Inicia o servidor web passando as funções de callback
    web_server_init(toggle_system_mode, check_current_mode);
    
    Serial.println("\n=======================================");
    Serial.print("ACESSE O PAINEL WEB EM: http://");
    Serial.println(WiFi.localIP());
    Serial.println("=======================================\n");
  }
  
  flash_blink(2, 100); 
  Serial.println("MODO ATUAL: TIMELAPSE");
}

void loop() {
  esp_task_wdt_reset();
  wifi_loop();

  if (current_mode == MODE_TIMELAPSE) {
    if (millis() - last_photo > interval_ms) {
      if (!wifi_connected()) {
          WiFi.reconnect();
          return;
      }

      last_photo = millis();
      String ts = time_get_timestamp();
      if(sd_available) sd_log(ts, "CICLO", "INICIO");

      Serial.println("\n--- Iniciando Captura ---");

      int brightness = camera_check_brightness();
      Serial.printf("Brilho medio: %d (Minimo: %d)\n", brightness, MIN_BRIGHTNESS);

      if (brightness == 0) {
          Serial.println("ERRO: Sensor retornou 0.");
          if(sd_available) sd_log(ts, "ERRO", "SENSOR_MORTO");
          flash_blink(10, 50);
          return;
      }

      if (brightness < MIN_BRIGHTNESS) {
          Serial.println("Imagem muito escura! Descartando.");
          if(sd_available) sd_log(ts, "CAPTURA", "DESCARTE_ESCURO");
          flash_blink(5, 50);
          return;
      }

      Serial.println("Ligando Flash para captura...");
      flash_force_on();
      delay(2000); 
      
      camera_fb_t *fb = camera_capture_with_timestamp(ts);
      flash_off();

      if (fb) {
        Serial.printf("Captura OK: %u bytes\n", fb->len);
        if(sd_available) sd_log(ts, "CAPTURA", "SUCESSO");
        
        String filename = "timelap_cam_" + ts + "_" + String(sequence) + ".jpg";
        bool success = drive_send(fb, filename);
        esp_camera_fb_return(fb);

        if (success) {
          Serial.println("Upload OK!");
          sequence++;
          if(sd_available) sd_log(ts, "UPLOAD", "SUCESSO");
          flash_blink(1, 100);
        } else {
          Serial.println("Falha no Upload");
          if(sd_available) sd_log(ts, "UPLOAD", "FALHA");
          flash_blink(3, 200);
        }
      } else {
        Serial.println("ERRO: Frame Buffer Nulo");
        if(sd_available) sd_log(ts, "CAPTURA", "ERRO_BUFFER");
        flash_blink(3, 200);
      }
    }
  } 
  else if (current_mode == MODE_WEBCAM) {
    // Modo Webcam: o servidor HTTP lida com o streaming em background.
    // Apenas mantemos o loop rodando e alimentando o Watchdog.
    yield();
  }
}