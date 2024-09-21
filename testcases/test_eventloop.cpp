#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <memory>
#include "rocket/common/log.h"
#include "rocket/common/config.h"
#include "rocket/net/fd_event.h"
#include "rocket/net/eventloop.h"
#include "rocket/net/wakeup_fd_event.h"
#include "rocket/net/timer_event.h"
#include "rocket/net/io_thread.h"
#include "rocket/net/io_thread_group.h"

void test_io_thread() {
    int listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0) {
        ERRORLOG("listenfd < 0");
        return;
    }

    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(11118);
    inet_aton("127.0.0.1", &addr.sin_addr);

    int ret = bind(listenfd, (sockaddr*)&addr, sizeof(addr));
    if (ret < 0) {
        ERRORLOG("bind error");
        return;
    }

    ret = listen(listenfd, 10);
    if (ret < 0) {
        ERRORLOG("listen error");
        return;
    }

    rocket::FdEvent event(listenfd);
    event.listen(rocket::FdEvent::IN_EVENT, [listenfd] () {
        sockaddr_in peer_addr;
        memset(&peer_addr, 0, sizeof(peer_addr));
        socklen_t peer_addr_len = sizeof(peer_addr);

        int connfd = accept(listenfd, (sockaddr*)&peer_addr, &peer_addr_len);
        if (connfd < 0) {
            ERRORLOG("accept error");
            return;
        }
        INFOLOG("accept a new connection, fd = %d, peer addr = %s:%d", connfd, inet_ntoa(peer_addr.sin_addr), ntohs(peer_addr.sin_port));
    });

    int i = 0;
    rocket::TimerEvent::s_ptr timer_event = std::make_shared<rocket::TimerEvent>(10000, true, [&i] () {
        INFOLOG("timer event triggered, i = %d", i++);
    });

    // rocket::IOThread io_thread;

    // io_thread.getEventLoop()->addEpollEvent(&event);
    // io_thread.getEventLoop()->addTimerEvent(timer_event);

    // io_thread.start();

    // io_thread.join();

    rocket::IOThreadGroup io_thread_group(2);
    rocket::IOThread * io_thread = io_thread_group.getIOThread();

    io_thread->getEventLoop()->addEpollEvent(&event);
    io_thread->getEventLoop()->addTimerEvent(timer_event);

    rocket::IOThread * io_thread2 = io_thread_group.getIOThread();
    io_thread2->getEventLoop()->addTimerEvent(timer_event);

    io_thread_group.start();

    io_thread_group.join();


}

int main() {
    rocket::Config::SetGlobalConfig("../config/rocket.xml");
    rocket::Logger::InitGlobalLogger();

    test_io_thread();
    // int listenfd = socket(AF_INET, SOCK_STREAM, 0);
    // if (listenfd < 0) {
    //     ERRORLOG("listenfd < 0");
    //     exit(listenfd);
    // }

    // struct sockaddr_in server_addr;
    // memset(&server_addr, 0, sizeof(server_addr));

    // server_addr.sin_family = AF_INET;
    // server_addr.sin_port = htons(8888);
    // inet_aton("127.0.0.1", &server_addr.sin_addr);

    // if (bind(listenfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
    //     ERRORLOG("bind error");
    //     exit(1);
    // }

    // if (listen(listenfd, 100) < 0) {
    //     ERRORLOG("listen error");
    //     exit(1);
    // }

    // rocket::FdEvent event(listenfd);
    // event.listen(rocket::FdEvent::IN_EVENT, [listenfd]() {
    //     sockaddr_in client_addr;
    //     socklen_t client_addr_len = sizeof(client_addr);
    //     memset(&client_addr, 0, sizeof(client_addr));

    //     int clientfd = accept(listenfd, (struct sockaddr*)&client_addr, &client_addr_len);

    //     DEBUGLOG("success accept client fd: %d, peer addr: %s:%d", clientfd, inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
    // });

    
    
    // rocket::EventLoop* eventloop = new rocket::EventLoop();

    // eventloop->addEpollEvent(&event);

    // int i = 0;
    // rocket::TimerEvent::s_ptr timer_event = std::make_shared<rocket::TimerEvent>(1000, true, [&i]() {
    //     DEBUGLOG("timer event: %d", i);
    //     i++;
    // });

    // eventloop->addTimerEvent(timer_event);

    // eventloop->loop();

    return 0;

}

