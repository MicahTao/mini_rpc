#ifndef ROCKET_NET_TCP_TCP_SERVER_H
#define ROCKET_NET_TCP_TCP_SERVER_H

#include <set>
#include "rocket/net/tcp/tcp_acceptor.h"
#include "rocket/net/tcp/tcp_connection.h"
#include "rocket/net/tcp/net_addr.h"
#include "rocket/net/eventloop.h"
#include "rocket/net/io_thread_group.h"
#include "rocket/net/fd_event.h"

namespace rocket {

class TcpServer {

public:

    TcpServer(NetAddr::s_ptr local_addr);

    ~TcpServer();

    void start();

private:
    
    void init();

    void onAccept();



private:

    TcpAcceptor::s_ptr m_acceptor;

    NetAddr::s_ptr m_local_addr;

    EventLoop* m_main_event_loop {nullptr};

    IOThreadGroup* m_io_thread_group {nullptr};

    FdEvent* m_server_fd_event {nullptr};

    int m_clients_counts {0};

    std::set<TcpConnection::s_ptr> m_connections;

};




}




#endif //ROCKET_NET_TCP_TCP_SERVER_H
