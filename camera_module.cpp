#include <Arduino.h>
#include "camera_module.h"

// Pinagem AI-Thinker
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

static bool camera_is_initialized = false;

void camera_init() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 10000000; // 10MHz para estabilidade
  config.pixel_format = PIXFORMAT_JPEG; 
  
  if(psramFound()){
    config.frame_size = FRAMESIZE_XGA; // 1024x768
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("CAM: Init Falhou com erro 0x%x\n", err);
    camera_is_initialized = false;
    return;
  }
  
  sensor_t * s = esp_camera_sensor_get();
  if (s == NULL) {
      Serial.println("CAM: Sensor ID invalido");
      camera_is_initialized = false;
      return;
  }

  // --- AJUSTES PARA MÁXIMA LUMINOSIDADE ---
  s->set_whitebal(s, 1);
  s->set_awb_gain(s, 1);
  s->set_wb_mode(s, 0);
  s->set_exposure_ctrl(s, 1);
  s->set_aec2(s, 0);
  s->set_gain_ctrl(s, 1);
  
  s->set_gainceiling(s, GAINCEILING_128X); // Máximo ganho de luz possível
  s->set_lenc(s, 1);                       // Correção de lente (clareia as bordas)
  s->set_brightness(s, 1);                 // Aumenta o brilho base
  
  camera_is_initialized = true;
  Serial.println("CAM: Inicializada OK (XGA + Max Light)");
}

int camera_check_brightness() {
  if (!camera_is_initialized) return 0;

  sensor_t * s = esp_camera_sensor_get();
  if (s == NULL) return 0;

  // Muda para Grayscale resolução mínima para análise rápida
  s->set_pixformat(s, PIXFORMAT_GRAYSCALE);
  s->set_framesize(s, FRAMESIZE_QQVGA);
  
  // Limpa buffer
  camera_fb_t *fb = esp_camera_fb_get();
  if(fb) esp_camera_fb_return(fb);
  
  fb = esp_camera_fb_get();
  if (!fb) return 0;

  long sum = 0;
  for (int i = 0; i < fb->len; i+=4) { 
    sum += fb->buf[i];
  }
  int avg = sum / (fb->len / 4);
  
  esp_camera_fb_return(fb);

  // Restaura para XGA
  s->set_pixformat(s, PIXFORMAT_JPEG);
  if(psramFound()) s->set_framesize(s, FRAMESIZE_XGA); 
  else s->set_framesize(s, FRAMESIZE_SVGA);
  
  // Limpa frame de transição
  fb = esp_camera_fb_get();
  if(fb) esp_camera_fb_return(fb);
  
  return avg;
}

camera_fb_t* camera_capture_with_timestamp(String timestamp) {
  if (!camera_is_initialized) return NULL;
  
  // --- LIMPEZA DE BUFFER (FLUSH) ---
  // Descarta as fotos velhas/escuras tiradas enquanto o flash estava acendendo
  camera_fb_t *fb = esp_camera_fb_get();
  if(fb) esp_camera_fb_return(fb); 
  
  fb = esp_camera_fb_get();
  if(fb) esp_camera_fb_return(fb); 

  // Agora sim, captura a foto final, clara e com o sensor estabilizado
  fb = esp_camera_fb_get();
  
  if (!fb) {
      delay(100);
      fb = esp_camera_fb_get();
  }
  return fb;
}