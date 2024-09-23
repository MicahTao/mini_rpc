

#include "rocket/net/tcp/tcp_acceptor.h"
#include "rocket/common/log.h"
#include "rocket/net/tcp/net_addr.h"


int main() {
    rocket::Config::SetGlobalConfig("../config/rocket.xml");
    rocket::Logger::InitGlobalLogger();

    rocket::IPNetAddr addr("127.0.0.1", 12345);
    DEBUGLOG("test tcp addr: %s", addr.toString().c_str());
    rocket::TcpAcceptor acceptor(std::make_shared<rocket::IPNetAddr>(addr));
    // rocket::TcpAcceptor acceptor(std::make_shared<rocket::IPNetAddr>(std::move(addr)));

}