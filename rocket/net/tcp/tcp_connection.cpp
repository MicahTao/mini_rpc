#include <sys/socket.h>
#include <unistd.h>

#include "rocket/net/tcp/tcp_connection.h"
#include "rocket/common/log.h"
#include "rocket/net/fd_event_group.h"
#include "rocket/net/fd_event.h"

namespace rocket {
TcpConnection::TcpConnection(IOThread* io_thread, int fd, int buffer_size, NetAddr::s_ptr peer_addr)
    : m_io_thread(io_thread), m_fd(fd), m_peer_addr(peer_addr), m_state(TcpState::NotConnected) {
    m_read_buffer = std::make_shared<TcpBuffer>(buffer_size);
    m_write_buffer = std::make_shared<TcpBuffer>(buffer_size);

    m_fd_event = FdEventGroup::GetFdEventGroup()->getFdEvent(fd);
    m_fd_event->setNonBlock();
    m_fd_event->listen(FdEvent::IN_EVENT, std::bind(&TcpConnection::onRead, this));

    m_io_thread->getEventLoop()->addEpollEvent(m_fd_event);
}

TcpConnection::~TcpConnection() {
    DEBUGLOG("TcpConnection::~TcpConnection()")
}

void TcpConnection::onRead() {
    DEBUGLOG("TcpConnection::onRead()")
    // read data from socket to buffer
    if (m_state != TcpState::Connected) {
        ERRORLOG("TcpConnection::onRead() error, state is not connected");
        return;
    }

    bool is_read_all = false;
    bool is_close = false;

    while (!is_read_all) {
        if (m_read_buffer->writeableBytes() == 0) {
            m_read_buffer->resizeBuffer(m_read_buffer->writeIndex() * 2);
        }

        std::vector<char> buffer(m_read_buffer->writeableBytes());
        int n = read(m_fd, buffer.data(), m_read_buffer->writeableBytes());
        // DEBUGLOG("TcpConnection::onRead() read %d bytes from address %s, client fd %d", n, m_peer_addr->toString().c_str(), m_fd);
        if (n > 0) {
            if (m_read_buffer->writeableBytes() > n) {
                is_read_all = true;
            }
            DEBUGLOG("TcpConnection::onRead() to write %d bytes to buffer %d", n, buffer.size());
            m_read_buffer->writeToBuffer(buffer.data(), n);
        } else if (n == 0) {
            is_read_all = true;
            is_close = true;
        } else if (n == -1 && errno == EAGAIN) {
            is_read_all = true;
        }

    }

    if (is_close) {
        INFOLOG("TcpConnection::onRead() close connection, peer address %s, client fd %d",m_peer_addr->toString().c_str(), m_fd);
        clear();
        return;
    }

    if (!is_read_all) {
        ERRORLOG("TcpConnection::onRead() read error, not read eof, peer address %s, client fd %d", m_peer_addr->toString().c_str(), m_fd);
    }

    excute();

}


void TcpConnection::onWrite() {
    DEBUGLOG("TcpConnection::onWrite()");

    if (m_state != TcpState::Connected) {
        ERRORLOG("TcpConnection::onWrite() connection state is not connected, peer address %s, client fd %d", m_peer_addr->toString().c_str(), m_fd);
        return;
    }

    bool is_wrote_all = false;
    while (!is_wrote_all) {
        if (m_write_buffer->readableBytes() == 0) {
            DEBUGLOG("TcpConnection::onWrite() write buffer is empty, peer address %s, client fd %d");
            is_wrote_all = true;
            break;
        }

        // issues: drop message if socket write buffer is full
        std::vector<char> buffer;
        m_write_buffer->readFromBuffer(buffer, m_write_buffer->readableBytes());

        int n = write(m_fd, buffer.data(), buffer.size());
        if (n >= buffer.size()) {
            is_wrote_all = true;
        } else if (n == -1 && errno == EAGAIN) {
            ERRORLOG("TcpConnection::onWrite() write error EAGIN, peer address %s, client fd %d", m_peer_addr->toString().c_str(), m_fd);
            break;
        }
    }

    if (is_wrote_all) {
        DEBUGLOG("TcpConnection::onWrite() write all data, peer address %s, client fd %d", m_peer_addr->toString().c_str(), m_fd);
        m_fd_event->cancel(FdEvent::OUT_EVENT);
        m_io_thread->getEventLoop()->addEpollEvent(m_fd_event);
    }
}


void TcpConnection::excute() {
    DEBUGLOG("TcpConnection::excute()");
    
    std::vector<char> buffer;
    m_read_buffer->readFromBuffer(buffer, m_read_buffer->readableBytes());

    std::string msg;
    for (auto &c : buffer) {
        msg += c;
    }

    INFOLOG("TcpConnection::excute() msg: %s, from %s, client fd %d", msg.c_str(), m_peer_addr->toString().c_str(), m_fd);

    m_write_buffer->writeToBuffer(msg.c_str(), msg.size());

    m_fd_event->listen(FdEvent::OUT_EVENT, std::bind(&TcpConnection::onWrite, this));
    m_io_thread->getEventLoop()->addEpollEvent(m_fd_event);


}


void TcpConnection::setState(const TcpState state) {
    m_state = state;
}

TcpConnection::TcpState TcpConnection::getState() const {
    return m_state;
}

void TcpConnection::clear() {
    if (m_state == TcpState::Closed) {
        return;
    }
    m_fd_event->cancel(FdEvent::IN_EVENT);
    m_fd_event->cancel(FdEvent::OUT_EVENT);

    m_io_thread->getEventLoop()->removeEpollEvent(m_fd_event);
    m_state = TcpState::Closed;

}

void TcpConnection::shutdown() {
    if (m_state == TcpState::Closed || m_state == TcpState::NotConnected) {
        return;
    }

    m_state = TcpState::HalfClosing;

    ::shutdown(m_fd, SHUT_RDWR);
}

}