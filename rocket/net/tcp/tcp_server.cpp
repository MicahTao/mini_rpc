#include "rocket/net/tcp/tcp_server.h"
#include "rocket/net/tcp/tcp_connection.h"
#include "rocket/common/log.h"

namespace rocket {

TcpServer::TcpServer(NetAddr::s_ptr local_addr): m_local_addr(local_addr) {
    init();
    INFOLOG("TcpServer init on %s", m_local_addr->toString().c_str());
}

TcpServer::~TcpServer() {
    if (m_main_event_loop) {
        m_main_event_loop->stop();
        delete m_main_event_loop;
        m_main_event_loop = nullptr;
    }
}

void TcpServer::start() {
    m_io_thread_group->start();
    m_main_event_loop->loop();
}

void TcpServer::init() {
    m_acceptor = std::make_shared<TcpAcceptor>(m_local_addr);

    m_main_event_loop = EventLoop::GetCurrentEventLoop();

    m_io_thread_group = new rocket::IOThreadGroup(2);

    m_server_fd_event = new FdEvent(m_acceptor->getListeningSockFd()); // TODO: add to loop
    m_server_fd_event->listen(FdEvent::IN_EVENT, std::bind(&TcpServer::onAccept, this));

    m_main_event_loop->addEpollEvent(m_server_fd_event);
}

void TcpServer::onAccept() {
    // int client_fd = m_acceptor->accept();
    auto re = m_acceptor->accept();
    int client_fd = re.first;
    NetAddr::s_ptr client_addr = re.second;
    m_clients_counts++;
    INFOLOG("accept client fd %d", client_fd);

    IOThread* io_thread = m_io_thread_group->getIOThread();
    TcpConnection::s_ptr conn = std::make_shared<TcpConnection>(io_thread->getEventLoop(), client_fd, 128, client_addr);
    conn->setState(TcpConnection::Connected);

    m_connections.insert(conn);

    INFOLOG("add connection fd %d", client_fd);

}

}