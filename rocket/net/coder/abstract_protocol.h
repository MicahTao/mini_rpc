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

    std::string getReqId() const { return m_req_id; }

    void setReqId(const std::string& req_id) { m_req_id = req_id; }

protected:
    std::string m_req_id;



};




}







#endif //ROCKET_NET_ABSTRACT_PROTOCOL_H