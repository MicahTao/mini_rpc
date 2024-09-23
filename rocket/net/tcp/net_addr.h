#ifndef ROCKET_NET_TCP_NET_ADDR_H
#define ROCKET_NET_TCP_NET_ADDR_H

#include "arpa/inet.h"
#include "netinet/in.h"
#include <string>
#include <memory>

namespace rocket {
    
class NetAddr {

public:

    typedef std::shared_ptr<NetAddr> s_ptr;

    virtual sockaddr* getSockAddr() = 0;

    virtual socklen_t getSockAddrLen() = 0;

    virtual int getFamily() = 0;

    virtual std::string toString() = 0;

    virtual bool checkValid() = 0;


};


class IPNetAddr : public NetAddr {

public:

    IPNetAddr(const std::string& ip, uint16_t port);

    IPNetAddr(const sockaddr_in& addr);

    IPNetAddr(const std::string& addr);

    // IPNetAddr(const IPNetAddr& other) = default;

    // IPNetAddr(IPNetAddr&& other) = default;

    ~IPNetAddr() = default;

    sockaddr* getSockAddr() override {
        return (sockaddr*)&m_addr;
    }

    socklen_t getSockAddrLen() override {
        return sizeof(m_addr);
    }

    int getFamily() override {
        return AF_INET;
    }

    std::string toString() override {
        return m_ip + ":" + std::to_string(m_port);
    }

    bool checkValid() override;


private:

    sockaddr_in m_addr;
    std::string m_ip;
    uint16_t m_port {0};


};




}




#endif //ROCKET_NET_TCP_NET_ADDR_H