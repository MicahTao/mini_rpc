#ifndef ROCKET_TCP_TCP_CONNECTION_H
#define ROCKET_TCP_TCP_CONNECTION_H

#include <memory>
#include "rocket/net/tcp/net_addr.h"
#include "rocket/net/tcp/tcp_buffer.h"
#include "rocket/net/io_thread.h"


namespace rocket {


class TcpConnection {

public:

enum TcpState {
    NotConnected = 1,
    Connected,
    HalfClosing,
    Closed
};

enum TcpConnectionType {
    TcpConnectionTypeServer = 1,
    TcpConnectionTypeClient
};

public:
    typedef std::shared_ptr<TcpConnection> s_ptr;


public:
    TcpConnection(EventLoop * loop, int fd, int buffer_size, NetAddr::s_ptr peer_addr);
    ~TcpConnection();

    void onRead();
    void onWrite();
    void excute(); 

    void setState(const TcpState state);
    TcpState getState() const;

    void clear();

    void shutdown();


    void setConnectType(const TcpConnectionType type) {
        m_connect_type = type;
    }

private:

    // IOThread* m_io_thread {nullptr};
    EventLoop * m_event_loop {nullptr};

    NetAddr::s_ptr m_local_addr {nullptr};
    NetAddr::s_ptr m_peer_addr {nullptr};

    TcpBuffer::s_ptr m_read_buffer {nullptr};
    TcpBuffer::s_ptr m_write_buffer {nullptr};

    FdEvent* m_fd_event {nullptr};

    TcpState m_state;

    int m_fd {0};

    TcpConnectionType m_connect_type {TcpConnectionTypeServer};

};



}




#endif //ROCKET_TCP_TCP_CONNECTION_H