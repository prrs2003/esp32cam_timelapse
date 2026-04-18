#include "webcam_module.h"
#include <esp_task_wdt.h>

ToggleCallback mode_toggle_cb = NULL;
CheckModeCallback check_mode_cb = NULL;

httpd_handle_t camera_httpd = NULL;

#define PART_BOUNDARY "123456789000000000000987654321"
static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* _STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

static esp_err_t stream_handler(httpd_req_t *req) {
    camera_fb_t * fb = NULL;
    esp_err_t res = ESP_OK;
    size_t _jpg_buf_len = 0;
    uint8_t * _jpg_buf = NULL;
    char part_buf[128];

    // Se não estiver no modo webcam, recusa a conexão
    if (check_mode_cb && !check_mode_cb()) {
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }

    res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
    if (res != ESP_OK) return res;

    // Permite que o navegador aceite o stream sem bloqueios de segurança (CORS)
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

    while (true) {
        esp_task_wdt_reset(); 
        
        // Se o usuário mudar de modo via web, interrompe o stream
        if (check_mode_cb && !check_mode_cb()) {
            break; 
        }

        fb = esp_camera_fb_get();
        if (!fb) {
            Serial.println("Webcam: Falha ao capturar frame");
            res = ESP_FAIL;
        } else {
            _jpg_buf_len = fb->len;
            _jpg_buf = fb->buf;
        }

        // CORREÇÃO AQUI: A ordem obrigatória do protocolo MJPEG é: 
        // 1º BOUNDARY -> 2º HEADER (Content-Length) -> 3º IMAGEM (Buffer)
        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
        }
        if (res == ESP_OK) {
            size_t hlen = snprintf((char *)part_buf, 128, _STREAM_PART, _jpg_buf_len);
            res = httpd_resp_send_chunk(req, (const char *)part_buf, hlen);
        }
        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(req, (const char *)_jpg_buf, _jpg_buf_len);
        }

        if (fb) {
            esp_camera_fb_return(fb);
            fb = NULL;
            _jpg_buf = NULL;
        }

        if (res != ESP_OK) {
            break; 
        }
        
        // CORREÇÃO 2: Pequeno delay para o chip de Wi-Fi conseguir despachar os pacotes sem travar
        delay(30);
    }
    return res;
}

// Rota que é chamada quando o botão da página web é clicado
static esp_err_t toggle_handler(httpd_req_t *req) {
    if (mode_toggle_cb) {
        mode_toggle_cb(); // Avisa o loop principal para mudar o modo
    }
    // Redireciona de volta para a página inicial
    httpd_resp_set_status(req, "303 See Other");
    httpd_resp_set_hdr(req, "Location", "/");
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}

// Rota da página inicial (Painel de Controle)
static esp_err_t index_handler(httpd_req_t *req) {
    String html = "<html><head><meta name='viewport' content='width=device-width, initial-scale=1'><title>ESP32-CAM</title>";
    html += "<style>body{font-family: Arial; text-align: center; margin:0px auto; padding-top: 30px; background-color: #f0f0f0;}";
    html += "button{padding: 15px 30px; font-size: 20px; margin: 20px; cursor: pointer; background-color: #007BFF; color: white; border: none; border-radius: 8px; box-shadow: 0 4px 6px rgba(0,0,0,0.1);}";
    html += "img{max-width: 100%; height: auto; border: 3px solid #333; border-radius: 5px;}</style></head><body>";
    html += "<h1>Painel ESP32-CAM</h1>";
    
    bool is_webcam = (check_mode_cb && check_mode_cb());
    
    if (is_webcam) {
        html += "<h2 style='color: #d9534f;'>Modo Atual: WEBCAM (Ao Vivo)</h2>";
        // CORREÇÃO 3: Adicionado um número aleatório no final da URL para forçar o navegador a não usar cache
        html += "<img src='/stream?_cb=" + String(millis()) + "'>";
    } else {
        html += "<h2 style='color: #5cb85c;'>Modo Atual: TIMELAPSE</h2>";
        html += "<p>A câmera está tirando fotos e enviando para o Google Drive.</p>";
    }
    
    html += "<br><br><form action='/toggle' method='GET'><button type='submit'>Alternar Modo</button></form>";
    html += "</body></html>";

    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, html.c_str(), html.length());
    return ESP_OK;
}

void web_server_init(ToggleCallback toggle_cb, CheckModeCallback mode_cb) {
    mode_toggle_cb = toggle_cb;
    check_mode_cb = mode_cb;

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    config.ctrl_port = 80;
    config.max_uri_handlers = 8;

    httpd_uri_t index_uri = { .uri = "/", .method = HTTP_GET, .handler = index_handler, .user_ctx = NULL };
    httpd_uri_t toggle_uri = { .uri = "/toggle", .method = HTTP_GET, .handler = toggle_handler, .user_ctx = NULL };
    httpd_uri_t stream_uri = { .uri = "/stream", .method = HTTP_GET, .handler = stream_handler, .user_ctx = NULL };

    if (httpd_start(&camera_httpd, &config) == ESP_OK) {
        httpd_register_uri_handler(camera_httpd, &index_uri);
        httpd_register_uri_handler(camera_httpd, &toggle_uri);
        httpd_register_uri_handler(camera_httpd, &stream_uri);
        Serial.println("Servidor Web iniciado na porta 80");
    }
}