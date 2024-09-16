#ifndef ROCKET_NET_TIMEREVENT_H
#define ROCKET_NET_TIMEREVENT_H

#include <functional>
#include <memory>

namespace rocket {

class TimerEvent {

public:
    typedef std::shared_ptr<TimerEvent> s_ptr;

    TimerEvent(int interval, bool is_repeat, std::function<void()> cb);

    int64_t getArriveTime() const { return m_arrive_time; }
    int64_t getInterval() const { return m_interval; }
    bool isRepeat() const { return m_is_repeat; }
    bool isCancelled() const { return m_is_cancelled; }
    void setCancelled(bool cancelled) { m_is_cancelled = cancelled; }

    std::function<void()> getCallback() const { return m_callback; }

    void resetArriveTime();



private:
    int64_t m_arrive_time;
    int64_t m_interval;
    std::function<void()> m_callback;

    bool m_is_repeat {false};
    bool m_is_cancelled {false};






};



}




#endif //ROCKET_NET_TIMEREVENT_H