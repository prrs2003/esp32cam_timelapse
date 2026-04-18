#ifndef CONFIG_H
#define CONFIG_H

// ID do Google Script
#define google_script_id "AKfycbw8YsjzXFfx7kb4ArjuB80pITpIX25WNzA-z6GF15_-L3Lx66Gg-DiJCoPwqJgxBwrmNw"
#define photo_interval_minutes 2

#define ntp_server "pool.ntp.org"
#define gmt_offset_sec (-3 * 3600)
#define daylight_offset_sec 0

// Hardware ESP32-CAM AI-Thinker
#define flash_pin 4

#define captive_timeout 300000
#define SD_LOG_FILE "/log_v2_1.txt"
#define WDT_TIMEOUT_SECONDS 280

// Limiar de escuridão (0-255). Abaixo disso descarta.
#define MIN_BRIGHTNESS 15 

#endif