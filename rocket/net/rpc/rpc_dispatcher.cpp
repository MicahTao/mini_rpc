#include <google/protobuf/service.h>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/message.h>

#include "rocket/net/tcp/tcp_connection.h"
#include "rocket/net/tcp/net_addr.h"
#include "rocket/net/rpc/rpc_dispatcher.h"
#include "rocket/net/coder/tinypb_protocol.h"
#include "rocket/net/rpc/rpc_controller.h"
#include "rocket/common/log.h"
#include "rocket/common/error_code.h"

namespace rocket {


static RpcDispatcher * g_rpc_dispatcher = nullptr;

RpcDispatcher* RpcDispatcher::GetDispatcher() {
    if (g_rpc_dispatcher == nullptr) {
        g_rpc_dispatcher = new RpcDispatcher();
    }
    return g_rpc_dispatcher;
}


void RpcDispatcher::dispatch(AbstractProtocol::s_ptr request, AbstractProtocol::s_ptr response, TcpConnection* connection) {
    std::shared_ptr<TinyPbProtocol> req_protocol = std::dynamic_pointer_cast<TinyPbProtocol>(request);
    std::shared_ptr<TinyPbProtocol> resp_protocol = std::dynamic_pointer_cast<TinyPbProtocol>(response);

    resp_protocol->m_method_name = req_protocol->m_method_name;
    resp_protocol->m_msg_id = req_protocol->m_msg_id;
    
    std::string full_name = req_protocol->m_method_name;
    std::string service_name;
    std::string method_name;


    if (!parseServiceFullName(full_name, service_name, method_name)) {
        INFOLOG("parse service full name failed, full_name:{%s}", full_name.c_str());
        setTinyPbError(resp_protocol, ERROR_PARSE_SERVICE_NAME, "parse service full name failed");
        return;
    }

    auto it = m_service_map.find(service_name);
    if (it == m_service_map.end()) {
        INFOLOG("service not found, service_name:{%s} request_id:{%s}", service_name.c_str(), req_protocol->m_msg_id.c_str());
        setTinyPbError(resp_protocol, ERROR_SERVICE_NOT_FOUND, "service not found");
        return;
    }

    service_s_ptr service = it->second;

    const google::protobuf::MethodDescriptor *method = service->GetDescriptor()->FindMethodByName(method_name);
    if (method == nullptr) {
        INFOLOG("method not found, method_name:{%s} request_id:{%s}", method_name.c_str(), req_protocol->m_msg_id.c_str());
        setTinyPbError(resp_protocol, ERROR_METHOD_NOT_FOUND, "method not found");
        return;
    }

    google::protobuf::Message * req_msg = service->GetRequestPrototype(method).New();

    if (!req_msg->ParseFromString(req_protocol->m_pb_data)) {
        INFOLOG("parse request failed, method_name:{%s} request_id:{%s}", method_name.c_str(), req_protocol->m_msg_id.c_str());
        setTinyPbError(resp_protocol, ERROR_FAILED_DESERIALIZE, "parse request failed");
        if (req_msg) {
            delete req_msg;
            req_msg = nullptr;
        }
        return;
    }

    INFOLOG("dispatch request, method_name:{%s} request_id:{%s}, req_msg:{%s}", method_name.c_str(), req_protocol->m_msg_id.c_str(), req_msg->ShortDebugString().c_str());
    
    google::protobuf::Message * resp_msg = service->GetResponsePrototype(method).New();

    RpcController controller;
    controller.SetMsgId(req_protocol->m_msg_id);
    controller.SetRemoteAddr(connection->getLocalAddr());
    controller.SetLocalAddr(connection->getPeerAddr());
    service->CallMethod(method, &controller, req_msg, resp_msg, nullptr);

    if (!resp_msg->SerializeToString(&resp_protocol->m_pb_data)) {
        INFOLOG("serialize response failed, method_name:{%s} request_id:{%s}", method_name.c_str(), req_protocol->m_msg_id.c_str());
        setTinyPbError(resp_protocol, ERROR_FAILED_SERIALIZE, "serialize response failed");
        if (resp_msg) {
            delete resp_msg;
            resp_msg = nullptr;
        }
        if (resp_msg) {
            delete resp_msg;
            resp_msg = nullptr;
        }
        if (req_msg) {
            delete req_msg;
            req_msg = nullptr;
        }
        return;
    }

    resp_protocol->m_err_code = 0;
    INFOLOG("dispatch success, request id:{%s} req_msg:{%s}, resp_msg:{%s}", req_protocol->getMsgId().c_str(), req_msg->ShortDebugString().c_str(), resp_msg->ShortDebugString().c_str());

    delete req_msg;
    req_msg = nullptr;
    delete resp_msg;
    resp_msg = nullptr;


}

void RpcDispatcher::registerService(service_s_ptr service) {
    std::string service_name = service->GetDescriptor()->full_name();
    m_service_map[service_name] = service;
}

void RpcDispatcher::setTinyPbError(std::shared_ptr<TinyPbProtocol> msg, int32_t err_code, const std::string& err_info) {
    msg->m_err_code = err_code;
    msg->m_err_info = err_info;
    msg->m_err_info_len = err_info.length();
}

bool RpcDispatcher::parseServiceFullName(const std::string& full_name, std::string& service_name, std::string& method_name) {
    if (full_name.empty()) {
        ERRORLOG("parseServiceFullName: full_name is empty");
        return false;
    }

    size_t pos = full_name.find('.');
    if (pos == std::string::npos) {
        ERRORLOG("parseServiceFullName: full_name is invalid");
        return false;
    }

    service_name = full_name.substr(0, pos);
    method_name = full_name.substr(pos + 1);

    INFOLOG("parseServiceFullName: service_name=%s, method_name=%s, full_name=%s", service_name.c_str(), method_name.c_str(), full_name.c_str());

    return true;
}

}