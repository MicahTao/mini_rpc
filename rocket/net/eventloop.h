#ifndef ROCKET_NET_EVENTLOOP_H
#define ROCKET_NET_EVENTLOOP_H

#include <pthread.h>
#include <set>
#include <queue>
#include <functional>
#include "rocket/common/mutex.h"
#include "rocket/net/fd_event.h"
#include "rocket/net/wakeup_fd_event.h"
#include "rocket/net/timer.h"
#include "rocket/net/timer_event.h"

namespace rocket {

class EventLoop {

public:
    static EventLoop* GetCurrentEventLoop();

public:
    EventLoop();

    ~EventLoop();

    void loop();

    void wakeup();

    void stop();

    bool isInLoopThread();

    void addEpollEvent(FdEvent *event);

    void removeEpollEvent(FdEvent *event);

    void addTask(std::function<void()> cb, bool is_wakeup = false);

    void addTimerEvent(TimerEvent::s_ptr event);

    bool isLooping() {
        return m_is_looping;
    }

private:

    void initTimer();

    void dealWakeup();

    void initWakeupFdEvent();




private:

    pid_t m_thread_id {0};
    int m_epoll_fd {0};
    int m_wakeup_fd {0};

    WakeupFdEvent* m_wakeup_fd_event {nullptr};

    bool m_stop_flag {false};

    std::set<int> m_listening_fds;

    std::queue<std::function<void()>> m_pending_tasks; // 队列中存放的是回调函数

    Mutex m_mutex;

    Timer * m_timer {nullptr};

    bool m_is_looping {false};


};



}


#endif //ROCKET_NET_EVENTLOOP_H