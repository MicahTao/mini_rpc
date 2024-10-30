#include "rocket/net/rpc/rpc_channel.h"
#include "rocket/net/coder/tinypb_protocol.h"
#include "rocket/net/rpc/rpc_controller.h"
#include "rocket/net/tcp/tcp_client.h"
#include "rocket/common/log.h"
#include "rocket/common/msg_id_util.h"

namespace rocket {

RpcChannel::RpcChannel(NetAddr::s_ptr peer_addr) : m_peer_addr(peer_addr) {
    
}

void RpcChannel::CallMethod(
    const google::protobuf::MethodDescriptor* method,
    google::protobuf::RpcController* controller,
    const google::protobuf::Message* request,
    google::protobuf::Message* response,
    google::protobuf::Closure* done) {
    // TODO
    std::shared_ptr<rocket::TinyPbProtocol> req_protocol = std::make_shared<TinyPbProtocol>();

    RpcController * my_controller = dynamic_cast<RpcController*>(controller);
    if (!my_controller) {
        ERRORLOG("Rpc controller convert failed");
        return;
    }

    if (my_controller->GetMsgId().empty()) {
        my_controller->SetMsgId(MsgIdUtil::GenMsgId());
    } 
    req_protocol->setMsgId(my_controller->GetMsgId());
    req_protocol->m_method_name = method->full_name();
    INFOLOG("%S | Ppc call method: %s", my_controller->GetMsgId().c_str(), req_protocol->m_method_name.c_str());

    if (!request->SerializeToString(&req_protocol->m_pb_data)) {
        std::string err = "serialize request failed";
        ERRORLOG("%S | %s", my_controller->GetMsgId().c_str(), err.c_str());
        my_controller->SetFailed(err);
        return;
    }

    TcpClient client(m_peer_addr);
    client.connect([&client, req_protocol, done]() {
        client.writeMessage(req_protocol, [&client, req_protocol, done](AbstractProtocol::s_ptr) {
            INFOLOG("%s | Rpc call done %s", req_protocol->m_msg_id.c_str(), req_protocol->m_method_name.c_str());
            client.readMessage(req_protocol->getMsgId(), [done](AbstractProtocol::s_ptr resp_protocol) {
                std::shared_ptr<TinyPbProtocol> resp = std::dynamic_pointer_cast<TinyPbProtocol>(resp_protocol);
                INFOLOG("%s | Rpc call back %s", resp->m_msg_id.c_str(), resp->m_method_name.c_str());
                if (done) {
                    done->Run();
                }
            });
        });
    });


}




}