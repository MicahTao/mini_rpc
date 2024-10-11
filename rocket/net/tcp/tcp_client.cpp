#include <sys/socket.h>
#include <unistd.h>
#include <string.h>
#include "rocket/common/log.h"
#include "rocket/net/tcp/tcp_client.h"
#include "rocket/net/eventloop.h"
#include "rocket/net/fd_event_group.h"
#include "rocket/net/tcp/tcp_connection.h"

namespace rocket {

TcpClient::TcpClient(const NetAddr::s_ptr & peer_addr) : m_peer_addr(peer_addr) {
    m_event_loop = EventLoop::GetCurrentEventLoop();
    m_fd = socket(peer_addr->getFamily(), SOCK_STREAM, 0);

    if (m_fd < 0) {
        ERRORLOG("TcpClient::TcpClient() socket error: %s", strerror(errno));
        return;
    }

    m_fd_event = FdEventGroup::GetFdEventGroup()->getFdEvent(m_fd);
    m_fd_event->setNonBlock();

    DEBUGLOG("TcpClient::TcpClient() fd: %d", m_fd);
    m_connection = std::make_shared<TcpConnection>(m_event_loop, m_fd, 128, peer_addr, TcpConnection::TcpConnectionTypeClient);
    m_connection->setConnectType(TcpConnection::TcpConnectionTypeClient);
    m_connection->setState(TcpConnection::NotConnected);
}

TcpClient::~TcpClient() {
    DEBUGLOG("TcpClient::~TcpClient()");
    if (m_fd > 0) {
        close(m_fd);
    }

}

void TcpClient::connect(std::function<void()> done) {
    int rt = ::connect(m_fd, m_peer_addr->getSockAddr(), m_peer_addr->getSockAddrLen());
    if (rt < 0) {
        if (errno == EINPROGRESS) {
            m_fd_event->listen(FdEvent::OUT_EVENT, [this, done]() {
                bool is_connected = false;
                int error = 0;
                socklen_t len = sizeof(error);
                if (getsockopt(m_fd, SOL_SOCKET, SO_ERROR, &error, &len) < 0) {
                    ERRORLOG("TcpClient::connect() getsockopt error: %s", strerror(errno));
                } else {
                    DEBUGLOG("TcpClient::connect() connect success: %s", m_peer_addr->toString().c_str());
                    m_connection->setState(TcpConnection::Connected);
                    // if (done) done();
                    is_connected = true;
                }
                // must cancel OUT EVENT before call done
                m_fd_event->cancel(FdEvent::OUT_EVENT);
                m_event_loop->addEpollEvent(m_fd_event);

                if (is_connected && done) done();
            });

            m_event_loop->addEpollEvent(m_fd_event);
            if (!m_event_loop->isLooping()) {
                m_event_loop->loop();
            }
        } else {
            ERRORLOG("TcpClient::connect() connect error: %s", strerror(errno));
            // done();
        }
    } else {
        DEBUGLOG("TcpClient::connect() connect success");
        m_connection->setState(TcpConnection::Connected);
        if (done) done();
    }
}

// message is the parameter of the callback function
void TcpClient::readMessage(const std::string& req_id, std::function<void(AbstractProtocol::s_ptr)> done) {
    // DEBUGLOG("TcpClient::readMessage() read message:");
    m_connection->pushRecvMessage(req_id, done);
    m_connection->listenRead();
}

void TcpClient::writeMessage(AbstractProtocol::s_ptr message, std::function<void(AbstractProtocol::s_ptr)> done) {
    // DEBUGLOG("TcpClient::writeMessage() write message: %s", std::dynamic_pointer_cast<StringProtocol>(message)->info.c_str());
    m_connection->pushSendMessage(message, done);
    m_connection->listenWrite();
}




}