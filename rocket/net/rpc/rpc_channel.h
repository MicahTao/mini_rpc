#ifndef ROCKET_NET_RPC_RPC_CHANNEL_H
#define ROCKET_NET_RPC_RPC_CHANNEL_H

#include <memory>
#include <google/protobuf/service.h>
#include "rocket/net/tcp/net_addr.h"
#include "rocket/net/tcp/tcp_client.h"

namespace rocket {

class RpcChannel: public google::protobuf::RpcChannel, public std::enable_shared_from_this<RpcChannel> {

public:
  typedef std::shared_ptr<RpcChannel> s_ptr;
  typedef std::shared_ptr<google::protobuf::RpcController> controller_s_ptr;
  typedef std::shared_ptr<google::protobuf::Message> message_s_ptr;
  typedef std::shared_ptr<google::protobuf::Closure> closure_s_ptr;


  RpcChannel(NetAddr::s_ptr peer_addr);
  ~RpcChannel();

  void CallMethod(const google::protobuf::MethodDescriptor* method,
                google::protobuf::RpcController* controller,
                const google::protobuf::Message* request,
                google::protobuf::Message* response,
                google::protobuf::Closure* done
                ) override;

  void Init(controller_s_ptr controller, message_s_ptr request, message_s_ptr response, closure_s_ptr done);

  google::protobuf::RpcController * getController() { return m_controller.get(); }
  google::protobuf::Message * getRequest() { return m_request.get(); }
  google::protobuf::Message * getResponse() { return m_response.get(); }
  google::protobuf::Closure * getClosure() { return m_closure.get(); }

  TcpClient * getTcpClient() { return m_tcp_client.get(); }


private:
  NetAddr::s_ptr m_peer_addr {nullptr};
  NetAddr::s_ptr m_local_addr {nullptr};

  controller_s_ptr m_controller {nullptr};
  message_s_ptr m_request {nullptr};
  message_s_ptr m_response {nullptr};
  closure_s_ptr m_closure {nullptr};

  bool m_is_init {false};

  TcpClient::s_ptr m_tcp_client {nullptr};

};


}




#endif //ROCKET_NET_RPC_RPC_CHANNEL_H