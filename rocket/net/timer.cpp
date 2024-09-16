#include <sys/timerfd.h>
#include <unistd.h>
#include <string.h>

#include "rocket/net/timer.h"
#include "rocket/common/log.h"
#include "rocket/common/util.h"
#include "rocket/net/timer_event.h"

namespace rocket {
    
Timer::Timer() : FdEvent() {
    m_fd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    DEBUGLOG("Timer fd: %d", m_fd);

    listen(FdEvent::IN_EVENT, std::bind(&Timer::onTimer, this));

}


Timer::~Timer() {

}

void Timer::addTimerEvent(TimerEvent::s_ptr event) {
    bool is_reset_timefd = false;
    ScopeMutex<Mutex> lock(m_mutex);
    // DEBUGLOG("m_pending_events size: %d", m_pending_events.size());
    if (m_pending_events.empty()) {
        is_reset_timefd = true;
    } else {
        auto it = m_pending_events.begin();
        if ((*it).second->getArriveTime() > event->getArriveTime()) {
            is_reset_timefd = true;
        }
    }
    m_pending_events.emplace(event->getArriveTime(), event);
    lock.unlock();

    DEBUGLOG("add timer event: %ld, is_reset_timefd: %d", event->getArriveTime(), is_reset_timefd);
    if (is_reset_timefd) {
        resetArriveTime();
    }
}

void Timer::resetArriveTime() {
    ScopeMutex<Mutex> lock(m_mutex);
    auto tmp = m_pending_events;
    lock.unlock();

    if (tmp.empty()) {
        return;
    }

    int64_t now = getNowMs();
    auto it = tmp.begin();
    int64_t interval = 0;
    if (it->second->getArriveTime() > now) {
        interval = it->second->getArriveTime() - now;
    } else {
        interval = 100;
    }

    timespec ts;
    memset(&ts, 0, sizeof(ts));
    ts.tv_sec = interval / 1000;
    ts.tv_nsec = (interval % 1000) * 1000000;

    itimerspec value;
    memset(&value, 0, sizeof(value));
    value.it_value = ts;
    int rt = timerfd_settime(m_fd, 0, &value, NULL);
    if (rt < 0) {
        ERRORLOG("timerfd_settime failed, errno: %d, errmsg: %s", errno, strerror(errno));
    }
    DEBUGLOG("timerfd_settime success, reset to %lld, interval: %lld", now + interval, interval);

}

void Timer::removeTimerEvent(TimerEvent::s_ptr event) {
    event->setCancelled(true);
    ScopeMutex<Mutex> lock(m_mutex);
    
    auto begin = m_pending_events.lower_bound(event->getArriveTime());
    auto end = m_pending_events.upper_bound(event->getArriveTime());
    for (auto it = begin; it != end; ++it) {
        if (it->second == event) {
            m_pending_events.erase(it);
            break;
        }
    }
    lock.unlock();

    DEBUGLOG("remove timer event, event: %p, arrive time: %lld", event.get(), event->getArriveTime());
}

void Timer::onTimer() {
    DEBUGLOG("timerfd onTimer");
    char buf[8];
    while (!(read(m_fd, buf, sizeof(buf)) < 0 && errno == EAGAIN)) {
        // DEBUGLOG("timerfd onTimer, read success");
    }

    int64_t now = getNowMs();

    std::vector<TimerEvent::s_ptr> tmps;
    std::vector<std::pair<int64_t, std::function<void()>>> tasks;
    
    ScopeMutex<Mutex> lock(m_mutex);
    auto it = m_pending_events.begin();
    for (; it != m_pending_events.end(); ++it) {
        if (it->second->getArriveTime() <= now) {
            if (!it->second->isCancelled()) {
                tmps.push_back(it->second);
                tasks.push_back(std::make_pair(it->second->getArriveTime(), it->second->getCallback()));
            }
        } else {
            break;
        }
    }

    m_pending_events.erase(m_pending_events.begin(), it);
    lock.unlock();

    for (auto& event : tmps) {
        if (event->isRepeat()) {
            event->resetArriveTime();
            event->setCancelled(false);
            addTimerEvent(event);
            DEBUGLOG("timerfd onTimer, add repeat event");
        }
    }

    resetArriveTime(); // reset timerfd

    for (auto& task : tasks) {
        task.second();
    }
}
}