#include <assert.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <pthread.h>
#include <string.h>
#include <memory>

#include <google/protobuf/service.h>
#include "rocket/common/log.h"
#include "rocket/common/util.h"
#include "rocket/common/config.h"
#include "rocket/net/tcp/tcp_client.h"
#include "rocket/net/tcp/tcp_server.h"
#include "rocket/net/tcp/net_addr.h"

#include "rocket/net/coder/tinypb_coder.h"
#include "rocket/net/coder/tinypb_protocol.h"

#include "rocket/net/rpc/rpc_dispatcher.h"
#include "order.pb.h"

class OrderImpl : public Order {
public:

  void makeOrder(::google::protobuf::RpcController* controller,
               const ::makeOrderRequest* request,
               ::makeOrderResponse* response,
               ::google::protobuf::Closure* done) {
    INFOLOG("OrderImpl::makeOrder");
    if (request->price() < 10) {
        response->set_ret_code(-1);
        response->set_res_info("short balance");
        return;
    }
    response->set_order_id("20241025");
  }

};

void test_rpc_server() {
    rocket::IPNetAddr::s_ptr addr = std::make_shared<rocket::IPNetAddr>("127.0.0.1", 12346);
    DEBUGLOG("server addr: %s:%d", addr->toString().c_str());
    rocket::TcpServer server(addr);
    server.start();
}

int main() {
    rocket::Config::SetGlobalConfig("/home/nio/micah/rpc/rpc/config/rocket.xml");
    rocket::Logger::InitGlobalLogger();

    std::shared_ptr<OrderImpl> order_service = std::make_shared<OrderImpl>();
    rocket::RpcDispatcher::GetDispatcher()->registerService(order_service);

    test_rpc_server();
    return 0;
}
