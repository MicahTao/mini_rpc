#ifndef ROCKET_NET_RPC_RPC_CLOSURE_H
#define ROCKET_NET_RPC_RPC_CLOSURE_H

#include <google/protobuf/stubs/callback.h>
#include <functional>

namespace rocket {

class RpcCLosure : public google::protobuf::Closure {


public:
    RpcCLosure(std::function<void()> func) : m_func(func) {}
    ~RpcCLosure() override {}

    void Run() override {
        if (m_func) {
            m_func();
        }
    }

private:
    std::function<void()> m_func {nullptr};

};



}


#endif //ROCKET_NET_RPC_RPC_CLOSURE_H