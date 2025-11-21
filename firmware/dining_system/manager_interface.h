/**
 * manager_interface.h
 * Manager dashboard interface (OLED menu + keypad or web interface)
 */

#ifndef MANAGER_INTERFACE_H
#define MANAGER_INTERFACE_H

#include <Arduino.h>
#include "config.h"
#include "types.h"

/**
 * Manager Interface
 * Provides manager dashboard functionality
 */
class ManagerInterface {
public:
  /**
   * Check if manager mode trigger detected
   * @return true if manager mode should be entered
   */
  static bool checkManagerTrigger();
  
  /**
   * Enter manager mode
   * Displays menu and handles manager operations
   */
  static void enterManagerMode();
  
  /**
   * Update manager interface (call in loop when in manager mode)
   * @return true to continue manager mode, false to exit
   */
  static bool update();
  
  /**
   * Exit manager mode
   */
  static void exit();

private:
  static ManagerCredentials credentials;
  static int current_menu_selection;
  static bool in_manager_mode;
  
  // Menu options
  enum class ManagerMenu {
    VIEW_TRANSACTIONS,
    SYSTEM_STATUS,
    ENROLL_STUDENT,
    CLEAR_LOGS,
    EXIT,
    MENU_COUNT
  };
  
  // Menu handlers
  static void showMenu();
  static void handleViewTransactions();
  static void handleSystemStatus();
  static void handleEnrollStudent();
  static void handleClearLogs();
  
  // Authentication
  static bool authenticate();
};

#endif // MANAGER_INTERFACE_H

