#include "rocket/net/timer_event.h"
#include "rocket/common/log.h"
#include "rocket/common/util.h"

namespace rocket {

TimerEvent::TimerEvent(int interval, bool is_repeat, std::function<void()> cb)
    : m_interval(interval)
    , m_is_repeat(is_repeat)
    , m_callback(cb) {
        resetArriveTime();
    }

void TimerEvent::resetArriveTime() {
    m_arrive_time = getNowMs() + m_interval;
    DEBUGLOG("TimerEvent::resetArriveTime() arrive_time=%lld", m_arrive_time);
}

}