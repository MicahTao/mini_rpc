#include <sys/socket.h>
#include <unistd.h>

#include "rocket/net/tcp/tcp_connection.h"
#include "rocket/common/log.h"
#include "rocket/net/fd_event_group.h"
#include "rocket/net/fd_event.h"
#include "rocket/net/coder/tinypb_coder.h"

namespace rocket {
TcpConnection::TcpConnection(EventLoop * loop, int fd, int buffer_size, NetAddr::s_ptr peer_addr, TcpConnectionType type /*= TcpConnectionTypeServer*/)
    : m_event_loop(loop), m_fd(fd), m_peer_addr(peer_addr), m_state(TcpState::NotConnected), m_connect_type(type) {
    m_read_buffer = std::make_shared<TcpBuffer>(buffer_size);
    m_write_buffer = std::make_shared<TcpBuffer>(buffer_size);

    m_fd_event = FdEventGroup::GetFdEventGroup()->getFdEvent(fd);
    m_fd_event->setNonBlock();

    // m_fd_event->listen(FdEvent::IN_EVENT, std::bind(&TcpConnection::onRead, this));
    // m_event_loop->addEpollEvent(m_fd_event);

    m_coder = new TinyPbCoder();

    if (m_connect_type == TcpConnectionTypeServer) {
        listenRead();
    }
}

TcpConnection::~TcpConnection() {
    DEBUGLOG("TcpConnection::~TcpConnection()")
    if (m_coder) {
        delete m_coder;
        m_coder = nullptr;
    }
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

    if (m_connect_type == TcpConnectionTypeClient) {
        DEBUGLOG("TcpConnection::onWrite() connection type is client, peer address %s, client fd %d", m_peer_addr->toString().c_str(), m_fd);
        std::vector<AbstractProtocol::s_ptr> messages;
        for (auto& msg : m_send_callbacks) {
            messages.push_back(msg.first);
        }
        m_coder->encode(messages, m_write_buffer);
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
        m_event_loop->addEpollEvent(m_fd_event);
    }

    if (m_connect_type == TcpConnectionTypeClient) {
        for (auto& it : m_send_callbacks) {
            it.second(it.first);
        }
        m_send_callbacks.clear();
    }
}


void TcpConnection::excute() {
    DEBUGLOG("TcpConnection::excute()");
    if (m_connect_type == TcpConnectionTypeServer) {
        // std::vector<char> buffer;
        // m_read_buffer->readFromBuffer(buffer, m_read_buffer->readableBytes());

        // std::string msg(buffer.begin(), buffer.end());

        // INFOLOG("TcpConnection::excute()::server msg: %s, from %s, client fd %d", msg.c_str(), m_peer_addr->toString().c_str(), m_fd);

        // m_write_buffer->writeToBuffer(msg.c_str(), msg.size());

        // m_fd_event->listen(FdEvent::OUT_EVENT, std::bind(&TcpConnection::onWrite, this));
        // m_event_loop->addEpollEvent(m_fd_event);

        std::vector<AbstractProtocol::s_ptr> result;
        std::vector<AbstractProtocol::s_ptr> reply_msgs;
        m_coder->decode(result, m_read_buffer);
        for (auto &re : result) {
            INFOLOG("TcpConnection::excute()::server msg req id: %s, from %s, client fd %d", re->getMsgId().c_str(), m_peer_addr->toString().c_str(), m_fd);
            std::shared_ptr<TinyPbProtocol> reply = std::make_shared<TinyPbProtocol>();
            // reply->setMsgId(re->getMsgId());
            // reply->m_pb_data = "hello, this is rocket rpc server";
            RpcDispatcher::GetDispatcher()->dispatch(re, reply, this);
            reply_msgs.emplace_back(reply);
        }
        m_coder->encode(reply_msgs, m_write_buffer);
        listenWrite();
    } else {
        std::vector<AbstractProtocol::s_ptr> result;
        m_coder->decode(result, m_read_buffer);
        
        DEBUGLOG("TcpConnection::excute()::client result size: %d", result.size());

        for (auto &re : result) {
            std::string msg_id = re->getMsgId();
            auto it = m_recv_callbacks.find(msg_id);
            if (it != m_recv_callbacks.end()) {
                it->second(re);
                // it->second = nullptr; // if no delete, it will cause circular reference
            }
        }

    }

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

    m_event_loop->removeEpollEvent(m_fd_event);
    m_state = TcpState::Closed;

}

void TcpConnection::shutdown() {
    if (m_state == TcpState::Closed || m_state == TcpState::NotConnected) {
        return;
    }

    m_state = TcpState::HalfClosing;

    ::shutdown(m_fd, SHUT_RDWR);
}


void TcpConnection::listenWrite() {
    m_fd_event->listen(FdEvent::OUT_EVENT, std::bind(&TcpConnection::onWrite, this));
    m_event_loop->addEpollEvent(m_fd_event);
}

void TcpConnection::listenRead() {
    m_fd_event->listen(FdEvent::IN_EVENT, std::bind(&TcpConnection::onRead, this));
    m_event_loop->addEpollEvent(m_fd_event);
}

void TcpConnection::pushSendMessage(AbstractProtocol::s_ptr message, std::function<void(AbstractProtocol::s_ptr)> done) {
    m_send_callbacks.push_back(std::make_pair(message, done));
    DEBUGLOG("pushSendMessage, size: %d", m_send_callbacks.size());
}

void TcpConnection::pushRecvMessage(const std::string& msg_id, std::function<void(AbstractProtocol::s_ptr)> done) {
    m_recv_callbacks[msg_id] = done;
    DEBUGLOG("pushRecvMessage, size: %d", m_recv_callbacks.size());
}

}