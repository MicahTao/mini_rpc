#ifndef ROCKET_NET_FD_EVENT_H_
#define ROCKET_NET_FD_EVENT_H_

#include <sys/epoll.h>
#include <functional>

namespace rocket {

class FdEvent {
public:


    enum TriggerEvent {
        IN_EVENT = EPOLLIN,
        OUT_EVENT = EPOLLOUT
    };


    FdEvent(int fd);

    FdEvent();

    ~FdEvent() {}

    std::function<void()> handler(TriggerEvent event_type);

    void listen(TriggerEvent event_type, std::function<void()> cb);

    int getFd() const { return m_fd; }

    epoll_event getEpollEvent() const { return m_listen_events; }

    void setNonBlock();

    void cancel(FdEvent::TriggerEvent event_type);


private:

protected:

    int m_fd {-1};
    epoll_event m_listen_events;

    std::function<void()> m_read_cb;
    std::function<void()> m_write_cb;


};



}



#endif // ROCKET_NET_FD_EVENT_H_