#include <sys/socket.h>
#include <unistd.h>
#include <fcntl.h>
#include <assert.h>
#include <string.h>

#include "rocket/net/tcp/tcp_acceptor.h"
#include "rocket/net/tcp/net_addr.h"
#include "rocket/common/log.h"`

namespace rocket {


TcpAcceptor::TcpAcceptor(NetAddr::s_ptr local_addr): m_local_addr(local_addr) {
    
    if (!m_local_addr || !m_local_addr->checkValid()) {
        ERRORLOG("invalid local address")
        exit(1);
    }


    m_family = m_local_addr->getFamily();
    
    m_listen_sockfd = socket(m_family, SOCK_STREAM, 0);
    if (m_listen_sockfd < 0) {
        ERRORLOG("create listen socket failed");
    }

    int opt = 1;
    if (setsockopt(m_listen_sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        ERRORLOG("setsockopt failed, errno: %d, error: %s", errno, strerror(errno));
    }

    socklen_t len = m_local_addr->getSockAddrLen();
    if (bind(m_listen_sockfd, m_local_addr->getSockAddr(), len) < 0) {
        ERRORLOG("bind failed, errno: %d, error: %s", errno, strerror(errno));
        exit(0);
    }

    if (listen(m_listen_sockfd, 1024) < 0) {
        ERRORLOG("listen failed, errno: %d, error: %s", errno, strerror(errno));
        exit(0);
    }

    INFOLOG("create tcp acceptor success, local addr: %s", m_local_addr->toString().c_str());

    
}

TcpAcceptor::~TcpAcceptor() {

}

std::pair<int, NetAddr::s_ptr> TcpAcceptor::accept() {
    if (m_family == AF_INET) {
        struct sockaddr_in client_addr;
        memset(&client_addr, 0, sizeof(client_addr));
        socklen_t len = sizeof(client_addr);
        int client_sockfd = ::accept(m_listen_sockfd, (struct sockaddr *) &client_addr, &len);
        
        if (client_sockfd < 0) {
            ERRORLOG("accept failed, errno: %d, error: %s", errno, strerror(errno));
        }
        IPNetAddr::s_ptr peer_addr = std::make_shared<IPNetAddr>(client_addr);
        INFOLOG("accept a new connection, peer addr: %s", peer_addr->toString().c_str());
        return std::make_pair(client_sockfd, peer_addr);
    }
}


}