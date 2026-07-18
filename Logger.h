#ifndef LOGGER_H
#define LOGGER_H

#include <Arduino.h>
#define LOG_LEVEL_NONE    0
#define LOG_LEVEL_ERROR   1
#define LOG_LEVEL_WARN    2
#define LOG_LEVEL_INFO    3
#define LOG_LEVEL_DEBUG   4

#define LOG_LEVEL LOG_LEVEL_DEBUG
class Logger
{
public:

    static void begin(unsigned long baud = 115200);

    static void info(String msg);

    static void warn(String msg);

    static void error(String msg);

    static void success(String msg);

};

#endif