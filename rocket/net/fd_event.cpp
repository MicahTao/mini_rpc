
#include "rocket/net/fd_event.h"
#include "rocket/common/log.h"
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

namespace rocket {

FdEvent::FdEvent(int fd): m_fd(fd) {
    memset(&m_listen_events, 0, sizeof(m_listen_events));

}

FdEvent::FdEvent() {
    memset(&m_listen_events, 0, sizeof(m_listen_events));
}

std::function<void()> FdEvent::handler(TriggerEvent event_type) {
    if (event_type == TriggerEvent::IN_EVENT) {
        return m_read_cb;
    } else if (event_type == TriggerEvent::OUT_EVENT) {
        return m_write_cb;
    } else {
        return nullptr;
    }
}

void FdEvent::listen(TriggerEvent event_type, std::function<void()> cb) {
    m_listen_events.data.ptr = this;
    if (event_type == TriggerEvent::IN_EVENT) {
        m_listen_events.events |= EPOLLIN;
        m_read_cb = cb;
    } else if (event_type == TriggerEvent::OUT_EVENT) {
        m_listen_events.events |= EPOLLOUT;
        m_write_cb = cb;
    } else {
        return;
    }
}

void FdEvent::setNonBlock() {
    int flags = fcntl(m_fd, F_GETFL, 0);
    if (flags & O_NONBLOCK) {
        return;
    }
    fcntl(m_fd, F_SETFL, flags | O_NONBLOCK);
}

void FdEvent::cancel(FdEvent::TriggerEvent event_type) {
    if (event_type == TriggerEvent::IN_EVENT) {
        m_listen_events.events &= (~EPOLLIN);
    } else if (event_type == TriggerEvent::OUT_EVENT) {
        m_listen_events.events &= (~EPOLLOUT);
    }
}

}