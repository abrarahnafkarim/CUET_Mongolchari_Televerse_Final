/**
 * manager_interface.cpp
 * Implementation of manager interface
 */

#include "manager_interface.h"
#include "oled_ui.h"
#include "keypad_input.h"
#include "storage_manager.h"
#include "hardware_abstraction.h"
#include "api_client.h"
#include "security.h"

// Static member initialization
ManagerCredentials ManagerInterface::credentials;
int ManagerInterface::current_menu_selection = 0;
bool ManagerInterface::in_manager_mode = false;

bool ManagerInterface::checkManagerTrigger() {
  // Check if manager trigger sequence entered on keypad
  // For simplicity, check if "##" is in buffer (or special RFID card)
  
  // This is a simplified check - in real implementation, 
  // you'd monitor keypad input for the trigger sequence
  
  return false;  // Placeholder
}

void ManagerInterface::enterManagerMode() {
  DEBUG_PRINTLN("Manager: Entering manager mode");
  
  OledUI::clear();
  OledUI::showMessage(MSG_MANAGER_MODE, 0);
  OledUI::showMessage("Authenticating...", 1);
  
  // Authenticate manager
  if (!authenticate()) {
    DEBUG_PRINTLN("Manager: Authentication failed");
    OledUI::showError("Auth failed");
    delay(2000);
    return;
  }
  
  DEBUG_PRINTLN("Manager: Authentication successful");
  in_manager_mode = true;
  current_menu_selection = 0;
  
  showMenu();
}

bool ManagerInterface::update() {
  if (!in_manager_mode) {
    return false;
  }
  
  // Get keypad input
  char key = KeypadInput::getKey();
  
  if (key == '0') {
    return false;  // Exit manager mode
  }
  
  if (key) {
    int menu_count = (int)ManagerMenu::MENU_COUNT;
    
    switch (key) {
      case '2':  // Down
        current_menu_selection = (current_menu_selection + 1) % menu_count;
        showMenu();
        break;
        
      case '8':  // Up
        current_menu_selection = (current_menu_selection - 1 + menu_count) % menu_count;
        showMenu();
        break;
        
      case '#':  // Select
        switch ((ManagerMenu)current_menu_selection) {
          case ManagerMenu::VIEW_TRANSACTIONS:
            handleViewTransactions();
            break;
          case ManagerMenu::SYSTEM_STATUS:
            handleSystemStatus();
            break;
          case ManagerMenu::ENROLL_STUDENT:
            handleEnrollStudent();
            break;
          case ManagerMenu::CLEAR_LOGS:
            handleClearLogs();
            break;
          case ManagerMenu::EXIT:
            return false;
        }
        showMenu();
        break;
    }
  }
  
  delay(100);
  return true;
}

void ManagerInterface::exit() {
  DEBUG_PRINTLN("Manager: Exiting manager mode");
  in_manager_mode = false;
  credentials.authenticated = false;
  
  OledUI::clear();
  OledUI::showMessage("Exiting...", 0);
  delay(1000);
}

void ManagerInterface::showMenu() {
  const String menu_options[] = {
    "View Transactions",
    "System Status",
    "Enroll Student",
    "Clear Logs",
    "Exit"
  };
  
  OledUI::showMenu(menu_options, (int)ManagerMenu::MENU_COUNT, current_menu_selection);
}

void ManagerInterface::handleViewTransactions() {
  DEBUG_PRINTLN("Manager: View transactions");
  
  OledUI::clear();
  OledUI::showMessage("Loading...", 0);
  
  TransactionRecord transactions[MAX_TRANSACTIONS_DISPLAY];
  int count = StorageManager::getRecentTransactions(transactions, MAX_TRANSACTIONS_DISPLAY);
  
  if (count == 0) {
    OledUI::showMessage("No transactions", 1);
    delay(2000);
    return;
  }
  
  // Display transactions one by one
  for (int i = 0; i < count; i++) {
    OledUI::clear();
    OledUI::showMessage("Transaction " + String(i + 1) + "/" + String(count), 0);
    OledUI::showMessage(transactions[i].student_id, 1);
    OledUI::showMessage(transactions[i].result, 2);
    OledUI::showMessage(transactions[i].timestamp, 3);
    
    // Wait for key press to continue
    unsigned long start = millis();
    while (millis() - start < 5000) {
      char key = KeypadInput::getKey();
      if (key == '#' || key == '*') {
        break;
      }
      delay(100);
    }
  }
}

void ManagerInterface::handleSystemStatus() {
  DEBUG_PRINTLN("Manager: System status");
  
  SystemStatus status = HardwareAbstraction::getSystemStatus();
  OledUI::showSystemStatus(status);
  
  // Wait for key press
  unsigned long start = millis();
  while (millis() - start < 10000) {
    char key = KeypadInput::getKey();
    if (key == '#' || key == '*') {
      break;
    }
    delay(100);
  }
}

void ManagerInterface::handleEnrollStudent() {
  DEBUG_PRINTLN("Manager: Enroll student");
  
  OledUI::clear();
  OledUI::showMessage("Enroll Student", 0);
  OledUI::showMessage("Scan RFID card...", 1);
  
  // Read RFID
  String rfid_uid;
  if (!RFIDReader::readCardUID(rfid_uid, 15000)) {
    OledUI::showError("RFID timeout");
    delay(2000);
    return;
  }
  
  OledUI::showMessage("RFID: " + rfid_uid, 2);
  delay(1000);
  
  // Read PIN
  OledUI::showMessage("Enter PIN:", 3);
  String pin;
  if (!KeypadInput::readInput(pin, 15000)) {
    OledUI::showError("PIN timeout");
    delay(2000);
    return;
  }
  
  // Create student data
  StudentData student;
  student.student_id = "STU" + String(random(1000, 9999));
  student.name = "New Student";
  student.rfid_uid = rfid_uid;
  student.pin_hash = pin;  // Backend will hash it
  student.plan_type = "monthly";
  student.is_active = true;
  student.remaining_tokens = 60;
  
  // Try to enroll via API
  if (APIClient::enrollStudent(student)) {
    OledUI::showMessage("Enrolled!", 5);
    
    // Also cache locally
    StorageManager::cacheStudent(student);
  } else {
    OledUI::showError("Enroll failed");
  }
  
  delay(3000);
}

void ManagerInterface::handleClearLogs() {
  DEBUG_PRINTLN("Manager: Clear logs");
  
  OledUI::clear();
  OledUI::showMessage("Clear logs?", 0);
  OledUI::showMessage("# to confirm", 1);
  OledUI::showMessage("* to cancel", 2);
  
  unsigned long start = millis();
  while (millis() - start < 10000) {
    char key = KeypadInput::getKey();
    
    if (key == '#') {
      StorageManager::clearLogs();
      OledUI::showMessage("Logs cleared!", 3);
      delay(2000);
      return;
    } else if (key == '*') {
      OledUI::showMessage("Cancelled", 3);
      delay(2000);
      return;
    }
    
    delay(100);
  }
}

bool ManagerInterface::authenticate() {
  OledUI::clear();
  OledUI::showMessage("Manager PIN:", 0);
  
  KeypadInput::enable();
  
  String pin;
  if (!KeypadInput::readInput(pin, 30000)) {
    return false;
  }
  
  // Check default PIN or authenticate via API
  if (pin == MANAGER_DEFAULT_PIN) {
    credentials.authenticated = true;
    credentials.username = "Manager";
    credentials.auth_timestamp = millis();
    return true;
  }
  
  // Try API authentication
  if (APIClient::managerLogin(pin, credentials)) {
    return true;
  }
  
  return false;
}

