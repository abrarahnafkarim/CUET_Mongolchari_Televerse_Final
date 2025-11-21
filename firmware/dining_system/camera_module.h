/**
 * camera_module.h
 * ESP32-CAM camera module for face capture
 * Supports local face recognition or API-based recognition
 */

#ifndef CAMERA_MODULE_H
#define CAMERA_MODULE_H

#include <Arduino.h>
#include "esp_camera.h"
#include "config.h"

/**
 * Camera Module Manager
 * Handles camera initialization, capture, and face recognition
 */
class CameraModule {
public:
  /**
   * Initialize camera
   * @return true if successful
   */
  static bool begin();
  
  /**
   * Capture a single frame
   * @param fb_buffer Pointer to receive frame buffer
   * @return true if capture successful
   * 
   * Caller must call releaseFrameBuffer() after use
   */
  static bool captureFrame(camera_fb_t** fb_buffer);
  
  /**
   * Release frame buffer
   * @param fb Frame buffer to release
   */
  static void releaseFrameBuffer(camera_fb_t* fb);
  
  /**
   * Capture face image (JPEG)
   * @param image_buffer Pointer to receive image data
   * @param image_size Pointer to receive image size
   * @param timeout_ms Timeout for capture
   * @return true if face captured
   * 
   * Caller must free image_buffer after use
   */
  static bool captureFaceImage(uint8_t** image_buffer, size_t* image_size, 
                               unsigned long timeout_ms = FACE_CAPTURE_TIMEOUT_MS);
  
  /**
   * Convert image to Base64 string
   * @param image_data Image data
   * @param image_size Image size
   * @return Base64 encoded string
   */
  static String imageToBase64(const uint8_t* image_data, size_t image_size);
  
  /**
   * Power down camera (for sleep)
   */
  static void powerDown();
  
  /**
   * Power up camera (from sleep)
   */
  static void powerUp();
  
  /**
   * Check if camera is ready
   */
  static bool isReady();
  
  /**
   * Get camera configuration
   */
  static camera_config_t getCameraConfig();

private:
  static bool initialized;
  static bool powered_on;
};

#endif // CAMERA_MODULE_H

