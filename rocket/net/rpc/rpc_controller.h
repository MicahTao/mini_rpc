#ifndef ROCKET_NET_RPC_RPC_CONTROLLER_H
#define ROCKET_NET_RPC_RPC_CONTROLLER_H

#include <google/protobuf/service.h>
#include <google/protobuf/stubs/callback.h>
#include <string>

#include "rocket/net/tcp/net_addr.h"


namespace rocket {

class RpcController :public google::protobuf::RpcController {

  public:

    RpcController() {}
    ~RpcController() {}

    void Reset() override;

    bool Failed() const override;

    std::string ErrorText() const override;

    void StartCancel() override;

    void SetFailed(const std::string& reason) override;

    bool IsCanceled() const override;

    void NotifyOnCancel(google::protobuf::Closure* callback) override;

    void SetError(int32_t error_code, const std::string& error_info);


    int32_t GetErrorCode() const;

    std::string GetErrorInfo() const;

    void SetMsgId(const std::string& msg_id);

    std::string GetMsgId() const;

    void SetRemoteAddr(const NetAddr::s_ptr remote_addr);

    NetAddr::s_ptr GetRemoteAddr() const;

    void SetLocalAddr(const NetAddr::s_ptr local_addr);

    NetAddr::s_ptr GetLocalAddr() const;

    void SetTimeout(int timeout_ms);

    int GetTimeout() const;

  private:

    int32_t m_error_code {0};

    std::string m_error_info;

    std::string m_msg_id;

    bool m_is_canceled {false};

    bool m_is_failed {false};

    NetAddr::s_ptr m_remote_addr;

    NetAddr::s_ptr m_local_addr;

    int m_timeout_ms {1000};


};


}


#endif //ROCKET_NET_RPC_RPC_CONTROLLER_H