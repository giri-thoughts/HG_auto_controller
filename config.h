#ifndef CONFIG_H
#define CONFIG_H

/*******************************************************
 * Project Information
 *******************************************************/
#define FIRMWARE_NAME      "HG Auto Controller"
#define FIRMWARE_VERSION   "1.0.0"

/*******************************************************
 * Debug
 *******************************************************/
#define DEBUG_BAUDRATE     115200

#define LOG_LEVEL_NONE     0
#define LOG_LEVEL_ERROR    1
#define LOG_LEVEL_WARN     2
#define LOG_LEVEL_INFO     3
#define LOG_LEVEL_DEBUG    4

#define LOG_LEVEL          LOG_LEVEL_DEBUG

#define HEALTH_CHECK_INTERVAL_MS   60000UL    // Every 1 minute
#define MAX_AT_FAILURES            3

/*******************************************************
 * SIM A7670C UART
 *******************************************************/
#define MODEM_BAUDRATE     115200

// ESP32 UART1
#define MODEM_RX_PIN       17
#define MODEM_TX_PIN       16

// PWRKEY Pin (Change if your wiring is different)
#define MODEM_PWRKEY_PIN   4

/*******************************************************
 * Timings
 *******************************************************/
#define AT_TIMEOUT_MS               1000UL

#define MODEM_BOOT_DELAY_MS        10000UL

#define SIM_CHECK_INTERVAL_MS       5000UL

#define NETWORK_CHECK_INTERVAL_MS  10000UL

#define SIGNAL_CHECK_INTERVAL_MS   30000UL

#define OPERATOR_CHECK_INTERVAL_MS 300000UL

#define NETWORK_TIMEOUT_MS         120000UL

#define NETWORK_RETRY_MS            30000UL

#define MODEM_RECOVERY_MS          300000UL

/*******************************************************
 * SMS
 *******************************************************/
#define SMS_MAX_LENGTH      160
#define SMS_PHONE_LENGTH    20

#endif