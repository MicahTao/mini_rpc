#ifndef ROCKET_NET_ABSTRACT_PROTOCOL_H
#define ROCKET_NET_ABSTRACT_PROTOCOL_H

#include <functional>
#include <memory>


namespace rocket {

class AbstractProtocol : public std::enable_shared_from_this<AbstractProtocol> {
public:

    typedef std::shared_ptr<AbstractProtocol> s_ptr;
    
    AbstractProtocol() = default;
    virtual ~AbstractProtocol() {}

    std::string getMsgId() const { return m_msg_id; }

    void setMsgId(const std::string& msg_id) { m_msg_id = msg_id; }

protected:
    std::string m_msg_id;



};




}







#endif //ROCKET_NET_ABSTRACT_PROTOCOL_H