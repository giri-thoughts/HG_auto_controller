#include "Logger.h"

void Logger::begin(unsigned long baud)
{
    Serial.begin(baud);

    while (!Serial);

    Serial.println();
    Serial.println("------------------------------------");
    Serial.println("HG AUTO CONTROLLER");
    Serial.println("------------------------------------");
}

void Logger::info(String msg)
{
    Serial.print("[INFO] ");
    Serial.println(msg);
}

void Logger::warn(String msg)
{
    Serial.print("[WARN] ");
    Serial.println(msg);
}

void Logger::error(String msg)
{
    Serial.print("[ERROR] ");
    Serial.println(msg);
}

void Logger::success(String msg)
{
    Serial.print("[OK] ");
    Serial.println(msg);
}