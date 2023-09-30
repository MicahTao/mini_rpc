#include <string>
#include <queue>
#include <semaphore.h>
#include "mutex.h"

#ifndef ROCKET_COMMON_LOG_H
#define ROCKET_COMMON_LOG_H

namespace rocket{

template<typename... Args>
std::string formatString(const char* str, Args&&... args)
{
    int size = fnprintf(nullptr, 0, str, args...);
    std:string result;
    if (size > 0)
    {
        result.resize(size);
        snprintf(&result[0], size + 1, str, args...);
    }
    return result;
}

#define DEBUGLOG(str, ...) \
    if ()

enum LogLevel {
    Unknown = 0,
    Debug = 1,
    Info = 2,
    Error = 3
};

std::string LogLevelToString(LogLevel level);
LogLevel StringToLogLevel(const std::string& log_level);

class LogEvent {
private:
    std::string m_file_name;
    std::string m_file_line;
    int32_t m_pid;
    int32_t m_thread_id;

    LogLevel m_level; 

public:

    LogEvent(LogLevel level) : m_level(level) {}
    std::string getFileName() const
    {
        return m_file_name;
    }

    LogLevel getLogLevel() const
    {
        return m_level;
    }

    std::string toString(); 
};

class Logger {
private:
    LogLevel m_set_level;
    std::queue<std::string> m_buffer;
    Mutex m_mutex;

public:
    Logger(LogLevel level) : m_set_level(level) {}

    void pushLog(const std::string& msg);

    void log();

    LogLevel getLoggerLevel()
    {
        return m_set_level;
    }

    static Logger* GetGlobalLog();
    static void InitGlobalLog();

};

}

#endif