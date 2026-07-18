#include "SIMManager.h"

const ModemInfo& SIMManager::getInfo()
{
    return info;
}

ModemStatus SIMManager::getStatus()
{
    return modemStatus;
}

const ModemEvents& SIMManager::getEvents()
{
    return events;
}

void SIMManager::clearEvents()
{
    events.clear();
}

/*******************************************************
 * Constructor
 *******************************************************/
SIMManager::SIMManager()
    : SerialAT(1),
      modem(SerialAT)
{
    modemStatus = MODEM_OFF;
    state = STATE_POWER_ON;

    stateStartTime = 0;
    lastActionTime = 0;
    lastNetworkCheck = 0;
}

/*******************************************************
 * Initialize SIM Manager
 *******************************************************/
bool SIMManager::begin()
{
    Logger::info("=================================");
    Logger::info("Initializing SIM Manager");
    Logger::info("=================================");

    SerialAT.begin(
        MODEM_BAUDRATE,
        SERIAL_8N1,
        MODEM_RX_PIN,
        MODEM_TX_PIN
    );

    pinMode(MODEM_PWRKEY_PIN, OUTPUT);
    digitalWrite(MODEM_PWRKEY_PIN, HIGH);

    resetStateMachine();

    return true;
}

/*******************************************************
 * Main Loop
 *******************************************************/
void SIMManager::loop()
{
    processSerial();
    switch(state)
{
case STATE_POWER_ON:
    processPowerOn();
    break;

case STATE_WAIT_AT:
    processWaitAT();
    break;

case STATE_CHECK_SIM:
    processSIM();
    break;

case STATE_SIM_MISSING:
    processSIMMissing();
    break;

case STATE_INIT_MODEM:
    processInit();
    break;

case STATE_WAIT_NETWORK:
    processNetwork();
    break;

case STATE_READ_INFO:
    processReadInfo();
    break;

case STATE_READY:
    processReady();
    break;

case STATE_RECOVER:
    processRecover();
    break;
}
}

/*******************************************************
 * Ready Status
 *******************************************************/
bool SIMManager::isReady()
{
    return info.modemReady && info.networkReady;
}

/*******************************************************
 * Return TinyGSM Modem Object
 *******************************************************/
TinyGsm& SIMManager::getModem()
{
    return modem;
}

bool SIMManager::isNetworkReady()
{
    return info.networkReady;
}

bool SIMManager::isSIMReady()
{
    return info.simReady;
}

String SIMManager::getIMEI()
{
    return info.imei;
}

String SIMManager::getICCID()
{
    return info.iccid;
}

String SIMManager::getOperator()
{
    return info.operatorName;
}

int SIMManager::getSignal()
{
    return info.signalQuality;
}

/*******************************************************
 * Reset State Machine
 *******************************************************/
void SIMManager::resetStateMachine()
{
    info.modemReady = false;
    info.networkReady = false;

    state = STATE_POWER_ON;

    stateStartTime = millis();
    lastActionTime = millis();
    lastNetworkCheck = millis();
}

/*******************************************************
 * Send AT Command
 *******************************************************/
bool SIMManager::sendATCommand(const String &cmd,
                               String &response,
                               uint32_t timeout)
{
    response = "";

    // Clear RX Buffer
    while (SerialAT.available())
    {
        SerialAT.read();
    }

    Logger::info(">> " + cmd);

    SerialAT.println(cmd);

    unsigned long start = millis();

    while (millis() - start < timeout)
    {
        while (SerialAT.available())
        {
            char c = SerialAT.read();

            response += c;
        }

        if (response.indexOf("OK") != -1)
        {
            Logger::info("<< " + response);

            return true;
        }

        if (response.indexOf("ERROR") != -1)
        {
            Logger::error(response);

            return false;
        }

        delay(2);
    }

    Logger::warn("AT Timeout");

    Logger::warn(response);

    return false;
}

/*******************************************************
 * Check Modem AT
 *******************************************************/
bool SIMManager::checkAT()
{
    String response;

    return sendATCommand("AT", response, 1000);
}

/*******************************************************
 * Power Key Pulse
 *******************************************************/
void SIMManager::powerPulse()
{
    Logger::info("Power Key Pulse");

    digitalWrite(MODEM_PWRKEY_PIN, LOW);

    delay(1200);

    digitalWrite(MODEM_PWRKEY_PIN, HIGH);

    Logger::info("Waiting Modem Boot...");
}

/*******************************************************
 * STATE_POWER_ON
 *******************************************************/
void SIMManager::processPowerOn()
{
    if (millis() - stateStartTime < 2000)
        return;

    Logger::info("Checking Modem...");

    if (checkAT())
    {
        Logger::success("Modem Already Running");

        state = STATE_INIT_MODEM;

        stateStartTime = millis();

        return;
    }

    Logger::warn("Modem OFF");

    powerPulse();

    state = STATE_WAIT_AT;

    stateStartTime = millis();
}

/*******************************************************
 * STATE_WAIT_AT
 *******************************************************/
void SIMManager::processWaitAT()
{
    if (millis() - stateStartTime < MODEM_BOOT_DELAY_MS)
        return;

    if (checkAT())
    {
        Logger::success("AT Communication Ready");

        state = STATE_INIT_MODEM;

        stateStartTime = millis();

        return;
    }

    Logger::warn("Still Waiting For Modem...");
}

void SIMManager::processInit()
{
    Logger::info("Initializing TinyGSM...");

    if (!modem.init())
    {
        Logger::error("TinyGSM Init Failed");

        state = STATE_RECOVER;

        stateStartTime = millis();

        return;
    }

    Logger::success("TinyGSM Initialized");

    state = STATE_CHECK_SIM;

    stateStartTime = millis();
}

bool SIMManager::checkSIM()
{
    String response;

    if (!sendATCommand("AT+CPIN?", response))
        return false;

    return response.indexOf("READY") >= 0;
}

void SIMManager::processSIM()
{
    if (millis() - lastSIMCheck < SIM_CHECK_INTERVAL_MS)
        return;

    lastSIMCheck = millis();

    Logger::info("Checking SIM...");

    if (!checkSIM())
    {
        if (info.simReady)    // Log only when state changes
            Logger::warn("SIM Removed");

        info.simReady = false;
        events.simRemoved = true;
        state = STATE_SIM_MISSING;
        stateStartTime = millis();

        return;
    }

    if (!info.simReady)
    {
        Logger::success("SIM Ready");
        events.simInserted = true;
    }

    info.simReady = true;

    // Continue with modem initialization
    state = STATE_INIT_MODEM;
    stateStartTime = millis();
}

bool SIMManager::checkRegistration()
{
    String response;

    if (!sendATCommand("AT+CEREG?", response))
        return false;

    response.replace("\r", "");
    response.replace("\n", "");

    Logger::info("Network Response : " + response);

    // Registered (Home)
    if (response.indexOf(",1") != -1)
        return true;

    // Registered (Roaming)
    if (response.indexOf(",5") != -1)
        return true;

    return false;
}

void SIMManager::processNetwork()
{
    // Check network every NETWORK_CHECK_INTERVAL_MS
    if (millis() - lastNetworkCheck < NETWORK_CHECK_INTERVAL_MS)
        return;

    lastNetworkCheck = millis();

    Logger::info("Checking Network...");

    if (checkRegistration())
    {
        info.networkReady = true;
        events.networkConnected = true;
        Logger::success("Network Registered");

        state = STATE_READ_INFO;
        stateStartTime = millis();

        return;
    }

    info.networkReady = false;
    events.networkDisconnected = true;
    Logger::warn("Waiting For Network...");

    // Give up after NETWORK_TIMEOUT_MS
    if (millis() - stateStartTime >= NETWORK_TIMEOUT_MS)
    {
        Logger::error("Network Registration Timeout");

        state = STATE_RECOVER;
        stateStartTime = millis();
    }
}

bool SIMManager::readSignal()
{
    int csq = modem.getSignalQuality();

    if (csq < 0)
        return false;

    info.signalQuality = csq;

    Logger::info("Signal : " + String(info.signalQuality));

    return true;
}

bool SIMManager::readOperator()
{
    info.operatorName = modem.getOperator();

    if (info.operatorName.length() == 0)
        return false;

    Logger::info("Operator : " + info.operatorName);

    return true;
}

bool SIMManager::readIMEI()
{
    info.imei = modem.getIMEI();

    if (info.imei.length() == 0)
        return false;

    Logger::info("IMEI : " + info.imei);

    return true;
}

bool SIMManager::readICCID()
{
    String response;

    if (!sendATCommand("AT+ICCID", response))
        return false;

    int start = response.indexOf("89");

    if (start < 0)
        return false;

    int end = response.indexOf("\r", start);

    if (end < 0)
        end = response.length();

    info.iccid = response.substring(start, end);
    info.iccid.trim();

    Logger::info("ICCID : " + info.iccid);

    return true;
}

void SIMManager::processReadInfo()
{
    Logger::info("================================");
    Logger::info("Reading Modem Information");
    Logger::info("================================");

    //----------------------------------------------------
    // IMEI
    //----------------------------------------------------
    if (readIMEI())
        Logger::success("IMEI      : " + info.imei);
    else
        Logger::warn("Unable to read IMEI");

    //----------------------------------------------------
    // ICCID
    //----------------------------------------------------
    if (readICCID())
    {
        Logger::success("ICCID     : " + info.iccid);

        // Detect SIM change
        if (lastICCID.length() == 0)
        {
            lastICCID = info.iccid;
        }
        else if (lastICCID != info.iccid)
        {
            Logger::warn("New SIM Card Detected");

            lastICCID = info.iccid;
            events.newSIMDetected = true;
        }
    }
    else
    {
        Logger::warn("Unable to read ICCID");
    }

    //----------------------------------------------------
    // Operator
    //----------------------------------------------------
    if (readOperator())
        Logger::success("Operator  : " + info.operatorName);
    else
        Logger::warn("Unable to read Operator");

    //----------------------------------------------------
    // Signal
    //----------------------------------------------------
    if (readSignal())
        Logger::success("Signal    : " + String(info.signalQuality));
    else
        Logger::warn("Unable to read Signal");

    Logger::info("================================");
    Logger::success("SIM Manager Ready");
    Logger::info("================================");

    state = STATE_READY;
    stateStartTime = millis();
}

void SIMManager::processReady()
{
    //====================================================
    // Check SIM Status
    //====================================================
    if (millis() - lastSIMCheck >= SIM_CHECK_INTERVAL_MS)
    {
        lastSIMCheck = millis();

        if (!checkSIM())
        {
            Logger::error("SIM Removed");

            setStatus(MODEM_SIM_MISSING);

            info.iccid = "";
            info.operatorName = "";
            info.signalQuality = 0;

            state = STATE_SIM_MISSING;
            stateStartTime = millis();

            return;
        }
    }

    //====================================================
    // Check Network Registration
    //====================================================
    if (millis() - lastNetworkCheck >= NETWORK_CHECK_INTERVAL_MS)
    {
        lastNetworkCheck = millis();

        if (!checkRegistration())
        {
            Logger::warn("Network Lost");

            info.networkReady = false;

            state = STATE_WAIT_NETWORK;
            stateStartTime = millis();

            return;
        }
    }

    //====================================================
    // Update Signal Strength
    //====================================================
    if (millis() - lastSignalRead >= SIGNAL_CHECK_INTERVAL_MS)
    {
        lastSignalRead = millis();

        readSignal();
    }

    //====================================================
    // Update Operator
    //====================================================
    if (millis() - lastOperatorRead >= OPERATOR_CHECK_INTERVAL_MS)
    {
        lastOperatorRead = millis();

        readOperator();
    }
    processHealth();
}

void SIMManager::processRecover()
{
    static bool waiting = false;

    if (!waiting)
    {
        Logger::warn("Recovery Started");

        setStatus(MODEM_SIM_MISSING);

        powerPulse();

        waiting = true;

        stateStartTime = millis();

        return;
    }

    if (millis() - stateStartTime >= MODEM_RECOVERY_MS)
    {
        waiting = false;
        events.modemRecovered = true;
        Logger::info("Retrying Modem Initialization");

        resetStateMachine();
    }
}

bool sendATCommand(
    const String &cmd,
    String &response,
    uint32_t timeout = AT_TIMEOUT_MS
);

void SIMManager::processSIMMissing()
{
    if(millis()-lastSIMCheck<SIM_CHECK_INTERVAL_MS)
        return;

    lastSIMCheck=millis();

    Logger::warn("Waiting For SIM...");

    if(checkSIM())
    {
        Logger::success("SIM Inserted");

        info.simReady=true;

        state=STATE_INIT_MODEM;
    }
}

void SIMManager::setStatus(ModemStatus status)
{
    modemStatus = status;

    switch (status)
    {
        case MODEM_OFF:
            info.modemReady = false;
            info.networkReady = false;
            info.simReady = false;
            break;

        case MODEM_BOOTING:
            info.modemReady = false;
            info.networkReady = false;
            break;

        case MODEM_SIM_MISSING:
            info.simReady = false;
            info.networkReady = false;
            info.modemReady = false;
            break;

        case MODEM_NETWORK_SEARCHING:
            info.simReady = true;
            info.networkReady = false;
            info.modemReady = false;
            break;

        case MODEM_REGISTERED:
            info.simReady = true;
            info.networkReady = true;
            info.modemReady = true;
            break;

        case MODEM_RECOVERING:
            info.modemReady = false;
            info.networkReady = false;
            break;

        default:
            break;
    }
}

void SIMManager::processSerial()
{
    while (SerialAT.available())
    {
        char c = SerialAT.read();

        rxBuffer += c;

        if (c == '\n')
        {
            rxBuffer.trim();

            if (rxBuffer.length())
            {
                Logger::info("RX : " + rxBuffer);

                processLine(rxBuffer);
            }

            rxBuffer = "";
        }
    }
}

void SIMManager::processLine(const String &line)
{
    //---------------------------------
    // New SMS
    //---------------------------------

    if (line.startsWith("+CMTI"))
    {
        Logger::info("SMS Notification");

        return;
    }

    //---------------------------------
    // Network Changed
    //---------------------------------

    if (line.startsWith("+CEREG"))
    {
        Logger::info("Network Event");

        return;
    }

    //---------------------------------
    // Incoming Call
    //---------------------------------

    if (line == "RING")
    {
        Logger::info("Incoming Call");

        return;
    }
}

void SIMManager::processHealth()
{
    if (millis() - lastHealthCheck < HEALTH_CHECK_INTERVAL_MS)
        return;

    lastHealthCheck = millis();

    Logger::info("Health Check...");

    if (checkAT())
    {
        atFailureCount = 0;
        Logger::success("Modem Healthy");
        return;
    }

    atFailureCount++;

    Logger::warn("AT Health Check Failed (" +
                 String(atFailureCount) + "/" +
                 String(MAX_AT_FAILURES) + ")");

    if (atFailureCount >= MAX_AT_FAILURES)
    {
        Logger::error("Modem Not Responding");

        state = STATE_RECOVER;
        stateStartTime = millis();
    }
}