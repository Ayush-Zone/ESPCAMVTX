#include "esp_camera.h"
#include <WiFi.h>
#include <WiFiUdp.h>

// WiFi AP credentials
const char* ssid = "ESP32-CAM";
const char* password = "12345678";

WiFiUDP udp;
#define UDP_PORT 1234

// ---- Camera pins for AI Thinker ESP32-CAM ----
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

// Packet config
#define CHUNK_SIZE 1024   // safe size under MTU
uint16_t frameID = 0;     // increments each frame

void setup() {
  Serial.begin(115200);

  // Start WiFi in AP mode
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);
  Serial.print("AP started. IP: ");
  Serial.println(WiFi.softAPIP());

  udp.begin(UDP_PORT);

  // Camera config
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  config.frame_size   = FRAMESIZE_QVGA;  // 320x240 for smoother streaming
  config.jpeg_quality = 20;
  config.fb_count     = 2;

  if (esp_camera_init(&config) != ESP_OK) {
    Serial.println("Camera init failed");
    while (true);
  }
}

void loop() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) return;

  frameID++;
  uint16_t totalPackets = (fb->len + CHUNK_SIZE - 1) / CHUNK_SIZE;

  for (uint16_t i = 0; i < totalPackets; i++) {
    int offset = i * CHUNK_SIZE;
    int size = (i == totalPackets - 1) ? (fb->len - offset) : CHUNK_SIZE;

    udp.beginPacket("192.168.4.2", UDP_PORT); // replace with client IP
    udp.write((uint8_t*)&frameID, sizeof(frameID));        // 2B frame ID
    udp.write((uint8_t*)&i, sizeof(i));                    // 2B packet ID
    udp.write((uint8_t*)&totalPackets, sizeof(totalPackets)); // 2B total count
    udp.write(fb->buf + offset, size);                     // chunk data
    udp.endPacket();
  }

  esp_camera_fb_return(fb);
}
