#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <memory>
#include <iostream>
#include "rocket/common/log.h"
#include "rocket/common/config.h"
#include "rocket/net/fd_event.h"
#include "rocket/net/eventloop.h"
#include "rocket/net/wakeup_fd_event.h"
#include "rocket/net/timer_event.h"
#include "rocket/net/io_thread.h"
#include "rocket/net/io_thread_group.h"
#include "rocket/net/tcp/net_addr.h"
#include "rocket/net/tcp/tcp_client.h"

void test_client() {

    // connect server
    // write some massage
    // read response

    int listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0) {
        ERRORLOG("listenfd < 0");
        return;
    }

    sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(12345);
    inet_aton("127.0.0.1", &server_addr.sin_addr);

    int rt = connect(listenfd, (sockaddr*)&server_addr, sizeof(server_addr));
    if (rt < 0) {
        ERRORLOG("connect < 0");
        return;
    }
    INFOLOG("connect success");

    std::string msg = "hello world";
    rt = write(listenfd, msg.c_str(), msg.size());
    if (rt < 0) {
        ERRORLOG("write < 0");
        return;
    }
    INFOLOG("write success");

    char buf[1024] = {0};
    rt = read(listenfd, buf, sizeof(buf));
    if (rt < 0) {
        ERRORLOG("read < 0");
        return;
    }
    INFOLOG("read success, size = %d, msg = %s", rt, buf);

    close(listenfd);

}

void test_tcp_client() {
    rocket::TcpClient client(std::make_shared<rocket::IPNetAddr>("127.0.0.1", 12345));
    client.connect([]() {
        DEBUGLOG("connect success,")
    }
    );
}

int main() {
    rocket::Config::SetGlobalConfig("/home/nio/micah/rpc/rpc/config/rocket.xml");
    rocket::Logger::InitGlobalLogger();

    // test_client();
    test_tcp_client();
    

    return 0;

}

