#ifndef ROCKET_NET_TCP_TCP_ACCEPTOR_H
#define ROCKET_NET_TCP_TCP_ACCEPTOR_H


#include "rocket/net/tcp/net_addr.h"

namespace rocket {

class TcpAcceptor {

public:

    TcpAcceptor(NetAddr::s_ptr local_addr);

    ~TcpAcceptor();

    int accept();



private:

    int m_family {-1};

    int m_listen_sockfd {-1};

    NetAddr::s_ptr m_local_addr;



};


}



#endif //ROCKET_NET_TCP_TCP_ACCEPTOR_H