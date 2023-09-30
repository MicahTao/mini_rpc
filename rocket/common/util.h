#include <sys/types.h>
#include <unistd.h>

#ifndef ROCKET_COMMON_UTIL_H
#define ROCKET_COMMON_UTIL_H


namespace rocket{

pid_t getPid();

pid_t getThreadId();

}


#endif