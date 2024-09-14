#ifndef ROCKET_COMMON_LOG_H
#define ROCKET_COMMON_LOG_H

#include <string>
#include <queue>
#include <memory>

#include "rocket/common/config.h"
#include "rocket/common/mutex.h"


namespace rocket {

template<typename... Args>
std::string formatString(const char * str, Args&&... args) {
    int size = snprintf(nullptr, 0, str, args...);
    std::string result;

    if (size > 0) {
        result.resize(size);
        snprintf(&result[0], size + 1, str, args...);
    }

    return result;
}


#define DEBUGLOG(str, ...) \
  if (rocket::Logger::GetGlobalLogger()->getLogLevel() <= rocket::Debug) \
  { \
    rocket::Logger::GetGlobalLogger()->pushLog((new rocket::LogEvent(rocket::LogLevel::Debug, __FILE__, __LINE__))->toString() \
    + rocket::formatString(str, ##__VA_ARGS__) + "\n"); \
    rocket::Logger::GetGlobalLogger()->log(); \
  } \

#define INFOLOG(str, ...) \
  if (rocket::Logger::GetGlobalLogger()->getLogLevel() <= rocket::Info) \
  { \
    rocket::Logger::GetGlobalLogger()->pushLog((new rocket::LogEvent(rocket::LogLevel::Info, __FILE__, __LINE__))->toString() \
    + rocket::formatString(str, ##__VA_ARGS__) + "\n"); \
    rocket::Logger::GetGlobalLogger()->log(); \
  } \

#define ERRORLOG(str, ...) \
  if (rocket::Logger::GetGlobalLogger()->getLogLevel() <= rocket::Error) \
  { \
    rocket::Logger::GetGlobalLogger()->pushLog((new rocket::LogEvent(rocket::LogLevel::Error, __FILE__, __LINE__))->toString() \
    + rocket::formatString(str, ##__VA_ARGS__) + "\n"); \
    rocket::Logger::GetGlobalLogger()->log(); \
  } \

enum LogLevel {
    UnKnown = 0,
    Debug = 1,
    Info = 2,
    Error = 3,
};

class Logger {
public:
    Logger(LogLevel level) : m_set_level(level) {}

    void pushLog(const std::string & msg);

    void log();

    LogLevel getLogLevel() {
        return m_set_level;
    }

public:
    static Logger * GetGlobalLogger();
    
    static void InitGlobalLogger();


private:
    LogLevel m_set_level;
    std::queue<std::string> m_buffer;
    Mutex m_mutex;


};

std::string LogLevelToString(LogLevel level);

LogLevel StringToLogLevel(const std::string& level);

class LogEvent {
public:
    LogEvent(LogLevel level, const char * file_name, int32_t file_line): 
        m_level(level), m_file_name(file_name), m_file_line(file_line) {}

    std::string getFileName() const {
        return m_file_name;
    }

    LogLevel getLogLevel() const {
        return m_level;
    }

    std::string toString();



private:

    LogLevel m_level;

    std::string m_file_name;
    int32_t m_file_line;
    int32_t m_thread_id;
    int32_t m_pid;
    


};



}


#endif //ROCKET_COMMON_LOG_H