/**
 * oled_ui.cpp
 * Implementation of OLED UI manager
 */

#include "oled_ui.h"
#include "types.h"

// Static member initialization
OLED_DISPLAY_TYPE* OledUI::display = nullptr;
bool OledUI::initialized = false;
int OledUI::animation_frame = 0;

bool OledUI::begin() {
  // Initialize I2C on custom pins
  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  
  // Create display object
#ifdef OLED_DRIVER_SSD1306
  display = new Adafruit_SSD1306(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
#else
  display = new Adafruit_SH1106(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
#endif

  if (display == nullptr) {
    return false;
  }

  // Initialize display
  if (!display->begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    DEBUG_PRINTLN("OLED init failed");
    delete display;
    display = nullptr;
    return false;
  }

  initialized = true;
  display->clearDisplay();
  display->setTextSize(1);
  display->setTextColor(SSD1306_WHITE);
  display->setCursor(0, 0);
  display->display();
  
  return true;
}

void OledUI::clear() {
  if (!initialized || display == nullptr) return;
  display->clearDisplay();
  display->display();
}

void OledUI::showMessage(const String& message, int line, bool center) {
  if (!initialized || display == nullptr) return;
  
  int y = line * 8;  // Each line is 8 pixels tall for size 1 font
  
  if (center) {
    int16_t x1, y1;
    uint16_t w, h;
    display->getTextBounds(message.c_str(), 0, y, &x1, &y1, &w, &h);
    int x = (OLED_WIDTH - w) / 2;
    display->setCursor(x, y);
  } else {
    display->setCursor(0, y);
  }
  
  display->setTextSize(1);
  display->setTextColor(SSD1306_WHITE);
  display->println(message);
  display->display();
}

void OledUI::showWelcome() {
  if (!initialized || display == nullptr) return;
  
  clear();
  display->setTextSize(2);
  display->setCursor(10, 10);
  display->println("WELCOME");
  
  display->setTextSize(1);
  display->setCursor(5, 35);
  display->println("Look at camera");
  display->setCursor(10, 45);
  display->println("or tap card");
  
  display->display();
}

void OledUI::showProcessing(const String& message) {
  if (!initialized || display == nullptr) return;
  
  clear();
  display->setTextSize(1);
  display->setCursor(0, 0);
  display->println(message);
  
  // Simple loading animation
  int x = (animation_frame * 10) % (OLED_WIDTH - 20);
  display->fillRect(x, 20, 10, 5, SSD1306_WHITE);
  animation_frame++;
  
  display->display();
}

void OledUI::showResult(const String& result, const String& details, bool success) {
  if (!initialized || display == nullptr) return;
  
  clear();
  
  if (success) {
    // Inverted display for success
    display->fillRect(0, 0, OLED_WIDTH, 25, SSD1306_WHITE);
    display->setTextColor(SSD1306_BLACK);
  } else {
    display->setTextColor(SSD1306_WHITE);
  }
  
  // Show result in large text
  display->setTextSize(2);
  int16_t x1, y1;
  uint16_t w, h;
  display->getTextBounds(result.c_str(), 0, 5, &x1, &y1, &w, &h);
  int x = (OLED_WIDTH - w) / 2;
  display->setCursor(x, 5);
  display->println(result);
  
  // Show details in smaller text
  display->setTextColor(SSD1306_WHITE);
  display->setTextSize(1);
  display->setCursor(0, 30);
  display->println(details);
  
  display->display();
}

void OledUI::showError(const String& error) {
  if (!initialized || display == nullptr) return;
  
  clear();
  display->setTextSize(1);
  display->setCursor(0, 0);
  display->println("ERROR:");
  display->setCursor(0, 10);
  display->println(error);
  display->display();
}

void OledUI::showProgress(int progress, const String& label) {
  if (!initialized || display == nullptr) return;
  
  clear();
  
  // Show label
  display->setTextSize(1);
  display->setCursor(0, 0);
  display->println(label);
  
  // Show progress bar
  int bar_width = OLED_WIDTH - 10;
  int bar_height = 10;
  int fill_width = (bar_width * progress) / 100;
  
  display->drawRect(5, 20, bar_width, bar_height, SSD1306_WHITE);
  display->fillRect(5, 20, fill_width, bar_height, SSD1306_WHITE);
  
  // Show percentage
  display->setCursor(0, 35);
  display->print(progress);
  display->println("%");
  
  display->display();
}

void OledUI::showSystemStatus(const SystemStatus& status) {
  if (!initialized || display == nullptr) return;
  
  clear();
  display->setTextSize(1);
  
  display->setCursor(0, 0);
  display->print("WiFi: ");
  display->println(status.wifi_connected ? "OK" : "OFF");
  
  display->setCursor(0, 10);
  display->print("Camera: ");
  display->println(status.camera_ready ? "OK" : "FAIL");
  
  display->setCursor(0, 20);
  display->print("RFID: ");
  display->println(status.rfid_ready ? "OK" : "FAIL");
  
  display->setCursor(0, 30);
  display->print("Mem: ");
  display->print(status.free_heap / 1024);
  display->println(" KB");
  
  if (status.wifi_connected) {
    display->setCursor(0, 40);
    display->print("IP: ");
    display->println(status.ip_address);
  }
  
  display->display();
}

void OledUI::showMenu(const String options[], int count, int selected) {
  if (!initialized || display == nullptr) return;
  
  clear();
  display->setTextSize(1);
  
  int max_visible = 7;  // Max lines visible
  int start_idx = max(0, selected - max_visible + 1);
  
  for (int i = 0; i < min(count, max_visible); i++) {
    int idx = start_idx + i;
    if (idx >= count) break;
    
    display->setCursor(5, i * 8);
    if (idx == selected) {
      display->print("> ");
    } else {
      display->print("  ");
    }
    display->println(options[idx]);
  }
  
  display->display();
}

void OledUI::sleep() {
  if (!initialized || display == nullptr) return;
  display->ssd1306_command(SSD1306_DISPLAYOFF);
}

void OledUI::wake() {
  if (!initialized || display == nullptr) return;
  display->ssd1306_command(SSD1306_DISPLAYON);
}

bool OledUI::isReady() {
  return initialized && (display != nullptr);
}

