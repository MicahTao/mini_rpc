

#include "rocket/net/tcp/tcp_acceptor.h"
#include "rocket/common/log.h"
#include "rocket/net/tcp/net_addr.h"
#include "rocket/net/tcp/tcp_server.h"

void test_tcp_server() {
    rocket::IPNetAddr::s_ptr addr = std::make_shared<rocket::IPNetAddr>("127.0.0.1", 12345);
    DEBUGLOG("test tcp addr: %s", addr->toString().c_str());
    rocket::TcpServer server(addr);
    server.start();
}



int main() {
    rocket::Config::SetGlobalConfig("/home/nio/micah/rpc/rpc/config/rocket.xml");
    rocket::Logger::InitGlobalLogger();

    test_tcp_server();

    // rocket::IPNetAddr addr("127.0.0.1", 12345);
    // DEBUGLOG("test tcp addr: %s", addr.toString().c_str());
    // rocket::TcpAcceptor acceptor(std::make_shared<rocket::IPNetAddr>(addr));
    // rocket::TcpAcceptor acceptor(std::make_shared<rocket::IPNetAddr>(std::move(addr)));

}