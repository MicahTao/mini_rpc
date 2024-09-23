#include <cstring>
#include "rocket/net/tcp/net_addr.h"
#include "rocket/common/log.h"

namespace rocket {

IPNetAddr::IPNetAddr(const std::string& ip, uint16_t port): m_ip(ip), m_port(port) {
    memset(&m_addr, 0, sizeof(m_addr));
    m_addr.sin_family = AF_INET;
    m_addr.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &m_addr.sin_addr);
}

IPNetAddr::IPNetAddr(const sockaddr_in& addr) {
    m_ip = std::string(inet_ntoa(addr.sin_addr));
    m_port = ntohs(addr.sin_port);
    m_addr = addr;
}

IPNetAddr::IPNetAddr(const std::string& addr) {
    std::string::size_type pos = addr.find(':');
    if (pos == addr.npos) {
        ERRORLOG("invalid addr: %s", addr.c_str());
        return;
    }
    m_ip = addr.substr(0, pos);
    m_port = std::stoi(addr.substr(pos + 1));

    memset(&m_addr, 0, sizeof(m_addr));
    
    m_addr.sin_family = AF_INET;
    m_addr.sin_port = htons(m_port);
    inet_pton(AF_INET, m_ip.c_str(), &m_addr.sin_addr);
}


bool IPNetAddr::checkValid() {
    return m_ip.size() > 0 && m_port > 0 && m_port < 65536;
}

}