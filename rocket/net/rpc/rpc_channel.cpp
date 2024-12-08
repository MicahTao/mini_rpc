#include "rocket/net/rpc/rpc_channel.h"
#include "rocket/net/coder/tinypb_protocol.h"
#include "rocket/net/rpc/rpc_controller.h"
#include "rocket/net/tcp/tcp_client.h"
#include "rocket/common/log.h"
#include "rocket/common/msg_id_util.h"
#include "rocket/common/error_code.h"
#include <google/protobuf/service.h>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/message.h>

namespace rocket {

RpcChannel::RpcChannel(NetAddr::s_ptr peer_addr) : m_peer_addr(peer_addr) {
    m_tcp_client = std::make_shared<TcpClient>(peer_addr);
}

RpcChannel::~RpcChannel(){
  INFOLOG("~RpcChannel");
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
    INFOLOG("%s | Ppc call method: %s", my_controller->GetMsgId().c_str(), req_protocol->m_method_name.c_str());

    if (!m_is_init) {
        std::string err = "RpcChannel not init";
        ERRORLOG("%s | %s", my_controller->GetMsgId().c_str(), err.c_str());
        my_controller->SetError(ERROR_RPC_CHANNEL_INIT, err);
        return;
    }


    if (!request->SerializeToString(&req_protocol->m_pb_data)) {
        std::string err = "serialize request failed";
        ERRORLOG("%s | %s: %s", my_controller->GetMsgId().c_str(), err.c_str(), request->ShortDebugString().c_str());
        my_controller->SetError(ERROR_FAILED_SERIALIZE, err);
        return;
    }


    RpcChannel::s_ptr m_channel = shared_from_this();

    DEBUGLOG("1m channel count: %d", m_channel.use_count());

    m_tcp_client->connect([req_protocol, m_channel]() mutable {
        DEBUGLOG("2m channel count: %d", m_channel.use_count());
        m_channel->getTcpClient()->writeMessage(req_protocol, [req_protocol, m_channel](AbstractProtocol::s_ptr) mutable {
            DEBUGLOG("3m channel count: %d", m_channel.use_count());
            INFOLOG("%s | Rpc call done %s", req_protocol->m_msg_id.c_str(), req_protocol->m_method_name.c_str());

            m_channel->getTcpClient()->readMessage(req_protocol->getMsgId(), [m_channel](AbstractProtocol::s_ptr resp_msg) mutable {
                DEBUGLOG("4m channel count: %d", m_channel.use_count());
                std::shared_ptr<TinyPbProtocol> resp_protocol = std::dynamic_pointer_cast<TinyPbProtocol>(resp_msg);
                INFOLOG("%s | Rpc call back %s", resp_protocol->m_msg_id.c_str(), resp_protocol->m_method_name.c_str());

                RpcController * my_controller = dynamic_cast<RpcController*>(m_channel->getController());

                if (!m_channel->getResponse()->ParseFromString(resp_protocol->m_pb_data)) {
                    std::string err = "deserialize response failed";
                    ERRORLOG("%s | %s", resp_protocol->m_msg_id.c_str(), err.c_str());
                    my_controller->SetError(ERROR_FAILED_SERIALIZE, err);
                    return;
                }

                if (resp_protocol->m_err_code != 0) {
                    ERRORLOG("%s | call rpc method [%s] failed, errcode: %d, errinfo: %s", resp_protocol->getMsgId().c_str(), 
                             resp_protocol->m_method_name.c_str(),
                             resp_protocol->m_err_code, resp_protocol->m_err_info.c_str());
                    my_controller->SetError(resp_protocol->m_err_code, resp_protocol->m_err_info);
                    return;
                }

                if (m_channel->getClosure()) {
                    m_channel->getClosure()->Run();
                    m_channel->getTcpClient()->stop();
                }
                DEBUGLOG("-4m channel count: %d", m_channel.use_count());
                m_channel.reset(); // avoid circular reference
                // m_channel->m_tcp_client = nullptr; // avoid circular reference
            });
            DEBUGLOG("-3m channel count: %d", m_channel.use_count());
        });
        DEBUGLOG("-2m channel count: %d", m_channel.use_count());
    });
    DEBUGLOG("-1m channel count: %d", m_channel.use_count());

}

void RpcChannel::Init(controller_s_ptr controller, message_s_ptr request, message_s_ptr response, closure_s_ptr done) {
    if (m_is_init) {
        return;
    }
    m_controller = controller;
    m_request = request;
    m_response = response;
    m_closure = done;
    m_is_init = true;
}





}