/**
 * camera_module.cpp
 * Implementation of camera module
 */

#include "camera_module.h"
#include "base64.h"

// Static member initialization
bool CameraModule::initialized = false;
bool CameraModule::powered_on = false;

camera_config_t CameraModule::getCameraConfig() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = CAM_PIN_D0;
  config.pin_d1 = CAM_PIN_D1;
  config.pin_d2 = CAM_PIN_D2;
  config.pin_d3 = CAM_PIN_D3;
  config.pin_d4 = CAM_PIN_D4;
  config.pin_d5 = CAM_PIN_D5;
  config.pin_d6 = CAM_PIN_D6;
  config.pin_d7 = CAM_PIN_D7;
  config.pin_xclk = CAM_PIN_XCLK;
  config.pin_pclk = CAM_PIN_PCLK;
  config.pin_vsync = CAM_PIN_VSYNC;
  config.pin_href = CAM_PIN_HREF;
  config.pin_sscb_sda = CAM_PIN_SIOD;
  config.pin_sscb_scl = CAM_PIN_SIOC;
  config.pin_pwdn = CAM_PIN_PWDN;
  config.pin_reset = CAM_PIN_RESET;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  
  // Frame size and quality
  config.frame_size = CAMERA_FRAME_SIZE;
  config.jpeg_quality = CAMERA_JPEG_QUALITY;
  config.fb_count = CAMERA_FB_COUNT;
  
  return config;
}

bool CameraModule::begin() {
  DEBUG_PRINTLN("Camera: Initializing...");
  
  // Get camera configuration
  camera_config_t config = getCameraConfig();
  
  // Initialize camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    DEBUG_PRINT("Camera: Init failed with error 0x");
    DEBUG_PRINTLN(err, HEX);
    return false;
  }
  
  // Get camera sensor
  sensor_t* s = esp_camera_sensor_get();
  if (s == nullptr) {
    DEBUG_PRINTLN("Camera: Failed to get sensor");
    return false;
  }
  
  // Adjust sensor settings for face detection
  s->set_brightness(s, 0);     // -2 to 2
  s->set_contrast(s, 0);       // -2 to 2
  s->set_saturation(s, 0);     // -2 to 2
  s->set_special_effect(s, 0); // 0 to 6 (0 - No Effect)
  s->set_whitebal(s, 1);       // 0 = disable , 1 = enable
  s->set_awb_gain(s, 1);       // 0 = disable , 1 = enable
  s->set_wb_mode(s, 0);        // 0 to 4 - if awb_gain enabled
  s->set_exposure_ctrl(s, 1);  // 0 = disable , 1 = enable
  s->set_aec2(s, 0);           // 0 = disable , 1 = enable
  s->set_ae_level(s, 0);       // -2 to 2
  s->set_aec_value(s, 300);    // 0 to 1200
  s->set_gain_ctrl(s, 1);      // 0 = disable , 1 = enable
  s->set_agc_gain(s, 0);       // 0 to 30
  s->set_gainceiling(s, (gainceiling_t)0);  // 0 to 6
  s->set_bpc(s, 0);            // 0 = disable , 1 = enable
  s->set_wpc(s, 1);            // 0 = disable , 1 = enable
  s->set_raw_gma(s, 1);        // 0 = disable , 1 = enable
  s->set_lenc(s, 1);           // 0 = disable , 1 = enable
  s->set_hmirror(s, 0);        // 0 = disable , 1 = enable
  s->set_vflip(s, 0);          // 0 = disable , 1 = enable
  s->set_dcw(s, 1);            // 0 = disable , 1 = enable
  s->set_colorbar(s, 0);       // 0 = disable , 1 = enable
  
  initialized = true;
  powered_on = true;
  
  DEBUG_PRINTLN("Camera: Initialized successfully");
  return true;
}

bool CameraModule::captureFrame(camera_fb_t** fb_buffer) {
  if (!initialized || !powered_on) {
    DEBUG_PRINTLN("Camera: Not initialized or powered off");
    return false;
  }
  
  // Capture frame
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    DEBUG_PRINTLN("Camera: Frame capture failed");
    return false;
  }
  
  *fb_buffer = fb;
  return true;
}

void CameraModule::releaseFrameBuffer(camera_fb_t* fb) {
  if (fb) {
    esp_camera_fb_return(fb);
  }
}

bool CameraModule::captureFaceImage(uint8_t** image_buffer, size_t* image_size,
                                   unsigned long timeout_ms) {
  if (!initialized || !powered_on) {
    DEBUG_PRINTLN("Camera: Not initialized or powered off");
    return false;
  }
  
  DEBUG_PRINTLN("Camera: Capturing face image...");
  
  unsigned long start_time = millis();
  camera_fb_t* fb = nullptr;
  
  // Try to capture frame with timeout
  while (millis() - start_time < timeout_ms) {
    fb = esp_camera_fb_get();
    if (fb) {
      break;
    }
    delay(100);
  }
  
  if (!fb) {
    DEBUG_PRINTLN("Camera: Failed to capture frame");
    return false;
  }
  
  DEBUG_PRINT("Camera: Frame captured, size: ");
  DEBUG_PRINT(fb->len);
  DEBUG_PRINTLN(" bytes");
  
  // Allocate buffer for image
  *image_buffer = (uint8_t*)malloc(fb->len);
  if (*image_buffer == nullptr) {
    DEBUG_PRINTLN("Camera: Failed to allocate buffer");
    esp_camera_fb_return(fb);
    return false;
  }
  
  // Copy image data
  memcpy(*image_buffer, fb->buf, fb->len);
  *image_size = fb->len;
  
  // Return frame buffer
  esp_camera_fb_return(fb);
  
  DEBUG_PRINTLN("Camera: Face image captured successfully");
  return true;
}

String CameraModule::imageToBase64(const uint8_t* image_data, size_t image_size) {
  // Calculate Base64 encoded size
  size_t base64_size = ((image_size + 2) / 3) * 4;
  char* base64_buffer = (char*)malloc(base64_size + 1);
  
  if (base64_buffer == nullptr) {
    DEBUG_PRINTLN("Camera: Failed to allocate Base64 buffer");
    return "";
  }
  
  // Encode to Base64
  size_t encoded_len = base64_encode(base64_buffer, (char*)image_data, image_size);
  base64_buffer[encoded_len] = '\0';
  
  String base64_string = String(base64_buffer);
  free(base64_buffer);
  
  DEBUG_PRINT("Camera: Base64 encoded, length: ");
  DEBUG_PRINTLN(base64_string.length());
  
  return base64_string;
}

void CameraModule::powerDown() {
  if (!initialized) return;
  
  // Power down camera using PWDN pin
  if (CAM_PIN_PWDN >= 0) {
    pinMode(CAM_PIN_PWDN, OUTPUT);
    digitalWrite(CAM_PIN_PWDN, HIGH);
  }
  
  powered_on = false;
  DEBUG_PRINTLN("Camera: Powered down");
}

void CameraModule::powerUp() {
  if (!initialized) return;
  
  // Power up camera using PWDN pin
  if (CAM_PIN_PWDN >= 0) {
    pinMode(CAM_PIN_PWDN, OUTPUT);
    digitalWrite(CAM_PIN_PWDN, LOW);
    delay(100);  // Wait for camera to stabilize
  }
  
  powered_on = true;
  DEBUG_PRINTLN("Camera: Powered up");
}

bool CameraModule::isReady() {
  return initialized && powered_on;
}

