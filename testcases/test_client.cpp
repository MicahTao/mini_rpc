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
#include "rocket/net/coder/tinypb_protocol.h"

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
    client.connect([&client]() {
        DEBUGLOG("connect success,");
        // std::shared_ptr<rocket::StringProtocol> message= std::make_shared<rocket::StringProtocol>();
        // message->info = "hello rocket";
        // message->setMsgId("123456");
        std::shared_ptr<rocket::TinyPbProtocol> message = std::make_shared<rocket::TinyPbProtocol>();
        message->setMsgId("123456789");
        message->m_pb_data = "hello rocket, this is a test message for pb protocol";
        client.writeMessage(message, [](rocket::AbstractProtocol::s_ptr msg_ptr) {
            DEBUGLOG("write success: %s", std::dynamic_pointer_cast<rocket::TinyPbProtocol>(msg_ptr)->m_pb_data.c_str());
        });
        DEBUGLOG("write success")
        client.readMessage("123456789", [](rocket::AbstractProtocol::s_ptr msg_ptr) {
            auto msg = std::dynamic_pointer_cast<rocket::TinyPbProtocol>(msg_ptr);
            DEBUGLOG("read success: %s, request id = %s", msg->m_pb_data.c_str(), msg->getMsgId().c_str());
        });
        // message->setMsgId("123457");
        // client.writeMessage(message, [](rocket::AbstractProtocol::s_ptr msg_ptr) {
        //     DEBUGLOG("write success again: %s", std::dynamic_pointer_cast<rocket::StringProtocol>(msg_ptr)->info.c_str());
        // });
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

