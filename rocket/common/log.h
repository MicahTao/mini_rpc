#include <string>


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

enum logLevel {
    Debug = 1,
    Info = 2,
    Error = 3
};

std::string logLevelToString(logLevel level);

class LogEvent {
private:
    std::string m_file_name;
    std::string m_file_line;
    int32_t m_pid;
    int32_t m_thread_id;

    logLevel m_level; 

public:
    std::string getFileName() const
    {
        return m_file_name;
    }

    logLevel getLogLevel() const
    {
        return m_level;
    }

    std::string toString(); 
};

}

#endif