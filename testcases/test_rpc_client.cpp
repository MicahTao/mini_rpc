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
#include "rocket/net/coder/abstract_protocol.h"

#include "rocket/net/rpc/rpc_dispatcher.h"
#include "order.pb.h"

void test_rpc_client() {
    rocket::IPNetAddr::s_ptr addr = std::make_shared<rocket::IPNetAddr>("127.0.0.1", 12346);

    rocket::TcpClient client(addr);
    client.connect([addr, &client]() {
        DEBUGLOG("connected to %s", addr->toString().c_str());

        std::shared_ptr<rocket::TinyPbProtocol> msg = std::make_shared<rocket::TinyPbProtocol>();
        msg->setReqId("99998888");
        msg->m_method_name = "Order.makeOrder";

        makeOrderRequest request;
        request.set_price(100);
        request.set_goods("apple");

        if (!request.SerializeToString(&msg->m_pb_data)) {
            ERRORLOG("serialize failed");
            return;
        }

        client.writeMessage(msg, [request](rocket::AbstractProtocol::s_ptr msg) {
            DEBUGLOG("write message success, request: %s", request.ShortDebugString().c_str());
        });

        client.readMessage("99998888", [](rocket::AbstractProtocol::s_ptr msg) {
            std::shared_ptr<rocket::TinyPbProtocol> resp_msg = std::dynamic_pointer_cast<rocket::TinyPbProtocol>(msg);
            DEBUGLOG("read message success, request: %s : %s", resp_msg->getReqId().c_str(), resp_msg->m_pb_data.c_str());
            assert(resp_msg->m_method_name == "Order.makeOrder");
            makeOrderResponse response;
            if (!response.ParseFromString(resp_msg->m_pb_data)) {
                ERRORLOG("parse failed");
                return;
            }
            DEBUGLOG("response: %s", response.ShortDebugString().c_str());
            assert(response.order_id() == "20241025");
        });
    });

}

int main() {
    rocket::Config::SetGlobalConfig("/home/nio/micah/rpc/rpc/config/rocket.xml");
    rocket::Logger::InitGlobalLogger();
    test_rpc_client();
    return 0;
}