/**
 * oled_ui.h
 * OLED display manager for user interface
 * Supports SSD1306 and SH1106 drivers (easily swappable)
 */

#ifndef OLED_UI_H
#define OLED_UI_H

#include <Arduino.h>
#include <Wire.h>
#include "config.h"

// OLED driver selection
#ifdef OLED_DRIVER_SSD1306
  #include <Adafruit_SSD1306.h>
  #define OLED_DISPLAY_TYPE Adafruit_SSD1306
#else
  #include <Adafruit_SH1106.h>
  #define OLED_DISPLAY_TYPE Adafruit_SH1106
#endif

#include <Adafruit_GFX.h>

/**
 * OLED UI Manager
 * Provides high-level interface for displaying messages
 */
class OledUI {
public:
  /**
   * Initialize OLED display
   * @return true if successful
   */
  static bool begin();
  
  /**
   * Clear display
   */
  static void clear();
  
  /**
   * Show a text message at specified line
   * @param message Text to display
   * @param line Line number (0-7 for 64px height)
   * @param center Center text horizontally
   */
  static void showMessage(const String& message, int line, bool center = false);
  
  /**
   * Show welcome screen
   */
  static void showWelcome();
  
  /**
   * Show processing/loading animation
   * @param message Status message
   */
  static void showProcessing(const String& message);
  
  /**
   * Show result screen with large text
   * @param result Result message (APPROVED/DENIED)
   * @param details Additional details (smaller text)
   * @param success true for success (inverted display), false for error
   */
  static void showResult(const String& result, const String& details, bool success);
  
  /**
   * Show error message
   * @param error Error message
   */
  static void showError(const String& error);
  
  /**
   * Show progress bar
   * @param progress Progress percentage (0-100)
   * @param label Label text
   */
  static void showProgress(int progress, const String& label);
  
  /**
   * Show system status
   * @param status System status structure
   */
  static void showSystemStatus(const SystemStatus& status);
  
  /**
   * Show manager menu
   * @param options Array of menu options
   * @param count Number of options
   * @param selected Currently selected option
   */
  static void showMenu(const String options[], int count, int selected);
  
  /**
   * Put display to sleep (power saving)
   */
  static void sleep();
  
  /**
   * Wake display from sleep
   */
  static void wake();
  
  /**
   * Check if display is initialized
   */
  static bool isReady();

private:
  static OLED_DISPLAY_TYPE* display;
  static bool initialized;
  static int animation_frame;
};

#endif // OLED_UI_H

