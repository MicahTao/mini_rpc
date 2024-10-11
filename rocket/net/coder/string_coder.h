#ifndef ROCKET_NET_STRING_CODER_H
#define ROCKET_NET_STRING_CODER_H

#include <string>
#include "rocket/net/coder/abstract_coder.h"
#include "rocket/net/coder/abstract_protocol.h"

#include "rocket/net/coder/abstract_protocol.h"
namespace rocket {

class StringProtocol : public AbstractProtocol {

public:

    std::string info;

};



class StringCoder : public AbstractCoder {

public:

    void encode(const std::vector<AbstractProtocol::s_ptr>& messages, TcpBuffer::s_ptr out_buffer) {
        for (auto& message : messages) {
            auto string_message = std::dynamic_pointer_cast<StringProtocol>(message);
            if (string_message) {
                out_buffer->writeToBuffer(string_message->info.c_str(), string_message->info.length());
            }
        }
    }

    void decode(std::vector<AbstractProtocol::s_ptr>& out_messages, TcpBuffer::s_ptr buffer) {
        std::string message;
        while (buffer->readableBytes() > 0) {
            std::vector<char> re;
            buffer->readFromBuffer(re, buffer->readableBytes());
            message.append(re.begin(), re.end());
        }

        std::shared_ptr<StringProtocol> msg = std::make_shared<StringProtocol>();
        msg->info = message;
        msg->setReqId("123456");
        out_messages.push_back(msg);
    }



};



}





#endif //ROCKET_NET_STRING_CODER_H