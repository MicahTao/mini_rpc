#include "rocket/net/rpc/rpc_controller.h"

namespace rocket {

void RpcController::Reset() {
    m_error_code = 0;
    m_error_info = "";
    m_msg_id = "";
    m_is_failed = false;
    m_is_canceled = false;
    m_remote_addr = nullptr;
    m_local_addr = nullptr;
    m_timeout_ms = 1000;
}

void RpcController::SetFailed(const std::string& reason) {
    m_error_info = reason;
}

bool RpcController::Failed() const {
    return m_is_failed;
}

std::string RpcController::ErrorText() const {
    return m_error_info;
}

void RpcController::StartCancel() {
    m_is_canceled = true;
}

bool RpcController::IsCanceled() const {
    return m_is_canceled;
}

void RpcController::NotifyOnCancel(google::protobuf::Closure* callback) {

}

void RpcController::SetError(int32_t code, const std::string& error_info) {
    m_error_code = code;
    m_error_info = error_info;
}

int32_t RpcController::GetErrorCode() const{
    return m_error_code;
}

std::string RpcController::GetErrorInfo() const {
    return m_error_info;
}

void RpcController::SetMsgId(const std::string& msg_id) {
    m_msg_id = msg_id;
}

std::string RpcController::GetMsgId() const {
    return m_msg_id;
}

void RpcController::SetRemoteAddr(const NetAddr::s_ptr remote_addr) {
    m_remote_addr = remote_addr;
}

NetAddr::s_ptr RpcController::GetRemoteAddr() const {
    return m_remote_addr;
}

void RpcController::SetLocalAddr(const NetAddr::s_ptr local_addr) {
    m_local_addr = local_addr;
}

NetAddr::s_ptr RpcController::GetLocalAddr() const {
    return m_local_addr;
}

void RpcController::SetTimeout(int timeout_ms) {
    m_timeout_ms = timeout_ms;
}

int RpcController::GetTimeout() const {
    return m_timeout_ms;
}

} // namespace rocket