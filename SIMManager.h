#ifndef SIM_MANAGER_H
#define SIM_MANAGER_H

#include <Arduino.h>

#define TINY_GSM_MODEM_SIM7600
#include <TinyGsmClient.h>

#include "Config.h"
#include "Logger.h"

/*******************************************************
 * SIM Manager State Machine
 *******************************************************/
enum SIMState
{
    STATE_POWER_ON = 0,
    STATE_WAIT_AT,
    STATE_INIT_MODEM,
    STATE_CHECK_SIM,
    STATE_SIM_MISSING,
    STATE_WAIT_NETWORK,
    STATE_READ_INFO,
    STATE_READY,
    STATE_RECOVER
};

struct ModemInfo
{
    String model;
    String firmware;

    String imei;
    String iccid;
    String operatorName;

    int signalQuality;

    bool simReady;
    bool networkReady;
    bool modemReady;

    ModemInfo()
    {
        model = "";
        firmware = "";

        imei = "";
        iccid = "";
        operatorName = "";

        signalQuality = 0;

        simReady = false;
        networkReady = false;
        modemReady = false;
    }
};

struct ModemEvents
{
    bool simInserted;
    bool simRemoved;

    bool networkConnected;
    bool networkDisconnected;

    bool modemRecovered;

    bool newSIMDetected;

    ModemEvents()
    {
        clear();
    }

    void clear()
    {
        simInserted = false;
        simRemoved = false;

        networkConnected = false;
        networkDisconnected = false;

        modemRecovered = false;

        newSIMDetected = false;
    }
};

enum ModemStatus
{
    MODEM_OFF,
    MODEM_BOOTING,
    MODEM_SIM_MISSING,
    MODEM_NETWORK_SEARCHING,
    MODEM_REGISTERED,
    MODEM_RECOVERING
};

class SIMManager
{
public:

    SIMManager();

    bool begin();

    void loop();

    bool isReady();

    bool isNetworkReady();

    bool isSIMReady();

    TinyGsm& getModem();

    String getIMEI();

    String getICCID();

    String getOperator();

    int getSignal();

    const ModemInfo& getInfo();

const ModemEvents& getEvents();

ModemStatus getStatus();

void clearEvents();

private:

    /*******************************************************
     * Hardware
     *******************************************************/
    HardwareSerial SerialAT;
    TinyGsm modem;

    /*******************************************************
     * State Machine
     *******************************************************/
    SIMState state;

    unsigned long stateStartTime;
    unsigned long lastActionTime;
    unsigned long lastNetworkCheck;
    unsigned long networkStartTime;

    /*******************************************************
     * Status
     *******************************************************/
    ModemInfo info;

ModemEvents events;

ModemStatus modemStatus;
    /*******************************************************
     * Cached Modem Information
     *******************************************************/

    /*******************************************************
     * Internal Helpers
     *******************************************************/
    void resetStateMachine();

    bool sendATCommand(
        const String &cmd,
        String &response,
        uint32_t timeout = AT_TIMEOUT_MS
    );

    bool checkAT();

    bool checkSIM();

    bool checkRegistration();

    bool readIMEI();

    bool readICCID();

    bool readOperator();

    bool readSignal();

    void powerPulse();

    /*******************************************************
     * State Functions
     *******************************************************/
    void processPowerOn();

    void processWaitAT();

    void processInit();

    void processSIM();

    void processNetwork();

    void processReadInfo();

    void processReady();

    void processRecover();
    void processSIMMissing();
    void setStatus(ModemStatus status);

void processHealth();

bool readModel();

bool readFirmware();
unsigned long lastHealthCheck = 0;

uint8_t atFailureCount = 0;
String rxBuffer;

void processSerial();

void processLine(const String &line);
    bool lastSIMState = false;

String lastICCID = "";

unsigned long lastSIMCheck = 0;
unsigned long lastSignalRead = 0;
unsigned long lastOperatorRead = 0;
};

#endif