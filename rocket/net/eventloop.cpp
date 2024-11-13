
#include <sys/socket.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <string.h>

#include "rocket/net/eventloop.h"
#include "rocket/common/log.h"
#include "rocket/common/util.h"



#define ADD_TO_EPOLL() \
    auto it = m_listening_fds.find(fd_event->getFd()); \
    int op = EPOLL_CTL_ADD; \
    if (it != m_listening_fds.end()) { \
        op = EPOLL_CTL_MOD; \
    } \
    epoll_event tmp_event = fd_event->getEpollEvent(); \
    INFOLOG("EventLoop::addEpollEvent()  epoll_event.events = %d", (int)tmp_event.events); \
    int rt = epoll_ctl(m_epoll_fd, op, fd_event->getFd(), &tmp_event); \
    if (rt < 0) { \
        ERRORLOG("epoll_ctl error, errno: %d, %s", errno, strerror(errno)); \
    } \
    m_listening_fds.insert(fd_event->getFd()); \
    DEBUGLOG("EventLoop::addEpollEvent()  add event success, fd: %d", fd_event->getFd()); \

#define REMOVE_FROM_EPOLL() \
    auto it = m_listening_fds.find(fd_event->getFd()); \
    if (it == m_listening_fds.end()) { \
        ERRORLOG("EventLoop::removeEpollEvent()  fd_event->getFd(): %d not found in m_listening_fds", fd_event->getFd()); \
        return; \
    } \
    int op = EPOLL_CTL_DEL; \
    epoll_event tmp_event = fd_event->getEpollEvent(); \
    int rt = epoll_ctl(m_epoll_fd, op, fd_event->getFd(), &tmp_event); \
    if (rt < 0) { \
        ERRORLOG("epoll_ctl error, errno: %d, %s", errno, strerror(errno)); \
    } \
    m_listening_fds.erase(it); \
    DEBUGLOG("EventLoop::removeEpollEvent()  remove event success, fd: %d", fd_event->getFd()); \

namespace rocket {

static thread_local EventLoop* t_current_eventloop = nullptr;
static int g_epoll_max_timeout = 10000;
static int g_epoll_max_events = 10;

EventLoop::EventLoop() {
    if (t_current_eventloop) {
        ERRORLOG("EventLoop::EventLoop() t_current_eventloop is not nullptr, this thread has created event loop");
        exit(1);
    }
    m_thread_id = getThreadId();
    m_epoll_fd = epoll_create(10);

    if (m_epoll_fd == -1) {
        ERRORLOG("EventLoop::EventLoop() epoll_create failed, errno:%d", errno);
        exit(1);
    }

    initWakeupFdEvent();
    initTimer();

    t_current_eventloop = this;

}


EventLoop::~EventLoop() {
    close(m_epoll_fd);
    if (m_wakeup_fd_event) {
        delete m_wakeup_fd_event;
        m_wakeup_fd_event = nullptr;
    }
    if (m_timer) {
        delete m_timer;
        m_timer = nullptr;
    }
}

void EventLoop::initTimer() {
    m_timer = new Timer();
    addEpollEvent(m_timer);
}

void EventLoop::addTimerEvent(TimerEvent::s_ptr event) {
    m_timer->addTimerEvent(event);
}


void EventLoop::initWakeupFdEvent() {
    m_wakeup_fd = eventfd(0, EFD_NONBLOCK);
    if (m_wakeup_fd < 0) {
        ERRORLOG("EventLoop::initWakeupFdEvent() eventfd failed, errno:%d", errno);
        exit(1);
    }
    INFOLOG("EventLoop::initWakeupFdEvent() m_wakeup_fd:%d", m_wakeup_fd);

    m_wakeup_fd_event = new WakeupFdEvent(m_wakeup_fd);

    m_wakeup_fd_event->listen(FdEvent::IN_EVENT, [this]() {
        char buf[8];
        while(read(m_wakeup_fd, buf, sizeof(buf)) != -1 && errno != EAGAIN) {
            //INFOLOG("EventLoop::initWakeupFdEvent() read wakeup fd");
        }
        DEBUGLOG("EventLoop::initWakeupFdEvent() read wakeup fd[%d]", m_wakeup_fd);
    }
    );

    addEpollEvent(m_wakeup_fd_event);
}

void EventLoop::loop() {
    m_is_looping = true;
    while (!m_stop_flag) {
        ScopeMutex<Mutex> lock(m_mutex);
        std::queue<std::function<void()>> tmp_tasks;
        m_pending_tasks.swap(tmp_tasks);
        lock.unlock();

        while (!tmp_tasks.empty()) {
            std::function<void()> cb = tmp_tasks.front();
            tmp_tasks.pop();
            if (cb) {
                cb();
            }
        }

        int timeout = g_epoll_max_timeout;
        epoll_event result_events[g_epoll_max_events];

        int rt = epoll_wait(m_epoll_fd, result_events, g_epoll_max_events, timeout);
        DEBUGLOG("EventLoop::loop() epoll_wait return: %d", rt);
        if (rt < 0) {
            ERRORLOG("epoll wait error, errno: %d", errno);
        } else {
            for (int i = 0; i < rt; i++) {
                epoll_event trigger_event = result_events[i];
                FdEvent* fd_event = static_cast<FdEvent*>(trigger_event.data.ptr);
                if (!fd_event) {
                    ERRORLOG("fd_event is null, continue");
                    continue;
                }

                if (trigger_event.events & EPOLLIN) {
                    DEBUGLOG("EventLoop::loop() fd_event->fd:%d, IN_EVENT", fd_event->getFd());
                    addTask(fd_event->handler(FdEvent::IN_EVENT));
                }

                if (trigger_event.events & EPOLLOUT) {
                    DEBUGLOG("EventLoop::loop() fd_event->fd:%d, OUT_EVENT", fd_event->getFd());
                    addTask(fd_event->handler(FdEvent::OUT_EVENT));
                }
            }
        }


    }
}


void EventLoop::addTask(std::function<void()> cb, bool is_wakeup /*= false*/) {
    ScopeMutex<Mutex> lock(m_mutex);
    m_pending_tasks.push(cb);
    lock.unlock();
    DEBUGLOG("addTask: cb:%p, m_pending_tasks.size:%d", cb, m_pending_tasks.size());

    if (is_wakeup) {
        wakeup();
    }
}

void EventLoop::wakeup() {
    INFOLOG("wake up");
    m_wakeup_fd_event->wakeup();
}

void EventLoop::stop() {
    m_stop_flag = true;
    wakeup();
}

void EventLoop::dealWakeup() {
    DEBUGLOG("EventLoop::dealWakeup() read wakeup fd[%d]", m_wakeup_fd);
}



void EventLoop::addEpollEvent(FdEvent* fd_event) {
    if (isInLoopThread()) {
        ADD_TO_EPOLL();
    } else {
        addTask([this, fd_event]() {
            ADD_TO_EPOLL();
        }, true);
    }
}

void EventLoop::removeEpollEvent(FdEvent* fd_event) {
    if (isInLoopThread()) {
        REMOVE_FROM_EPOLL();
    } else {
        addTask([this, fd_event]() {
            REMOVE_FROM_EPOLL();
        }, true);
    }
}

bool EventLoop::isInLoopThread() {
    return m_thread_id == getThreadId();
}

EventLoop* EventLoop::GetCurrentEventLoop() {
    if (t_current_eventloop == nullptr) {
        t_current_eventloop = new EventLoop();
    }
    return t_current_eventloop;
}

}