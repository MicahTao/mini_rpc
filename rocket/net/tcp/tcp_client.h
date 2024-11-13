#ifndef ROCKET_NET_TCP_TCP_CLIENT_H
#define ROCKET_NET_TCP_TCP_CLIENT_H


#include <functional>
#include "rocket/common/log.h"
#include "rocket/net/tcp/net_addr.h"
#include "rocket/net/tcp/tcp_connection.h"
#include "rocket/net/eventloop.h"
#include "rocket/net/coder/abstract_protocol.h"


namespace rocket {

class TcpClient {

public:

    typedef std::shared_ptr<TcpClient> s_ptr;

    TcpClient(const NetAddr::s_ptr & peer_addr);

    ~TcpClient();

    void connect(std::function<void()> done);


    void readMessage(const std::string& msg_id, std::function<void(AbstractProtocol::s_ptr)> done);

    void writeMessage(AbstractProtocol::s_ptr message, std::function<void(AbstractProtocol::s_ptr)> done);

    void stop() {
        if (m_event_loop->isLooping())  {
            m_event_loop->stop();
        }
    }


private:

    NetAddr::s_ptr m_peer_addr;

    EventLoop * m_event_loop;

    int m_fd {-1};

    FdEvent * m_fd_event {nullptr};

    TcpConnection::s_ptr m_connection {nullptr};




};




}





#endif //ROCKET_NET_TCP_TCP_CLIENT_H