#ifndef ROCKET_NET_ABSTRACT_PROTOCOL_H
#define ROCKET_NET_ABSTRACT_PROTOCOL_H

#include <functional>
#include <memory>


namespace rocket {

class AbstractProtocol {
public:

    typedef std::shared_ptr<AbstractProtocol> s_ptr;
    
    AbstractProtocol() = default;
    virtual ~AbstractProtocol() = default;



};




}







#endif //ROCKET_NET_ABSTRACT_PROTOCOL_H