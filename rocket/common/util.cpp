#include "rocket/common/util.h"
#include <sys/types.h>
#include <sys/time.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>

namespace rocket{

static int g_pid = 0;
static thread_local int t_thread_id = 0;

pid_t getPid()
{
    if (g_pid != 0)
    {
        return g_pid;
    }
    return getpid();
}

pid_t getThreadId()
{
    if (t_thread_id != 0)
    {
        return t_thread_id;
    }
    // return syscall(SYS_gettid); 
    return gettid();
}

int64_t getNowMs() {
    timeval val;
    gettimeofday(&val, NULL);
    return val.tv_sec * 1000 + val.tv_usec / 1000;
}

int32_t getInt32FromBytes(const char* bytes) {
    int32_t re;
    memcpy(&re, bytes, sizeof(int32_t));
    return ntohl(re);
}

// int32_t getInt32FromBytes(const char* bytes) {
//     return ntohl(*(int32_t*)bytes);
// }

}