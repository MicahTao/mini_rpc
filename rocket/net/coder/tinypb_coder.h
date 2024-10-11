#ifndef ROCKET_NET_TINYPB_CODER_H
#define ROCKET_NET_TINYPB_CODER_H


#include "rocket/net/coder/abstract_coder.h"
#include "rocket/net/coder/tinypb_protocol.h"


namespace rocket {

class TinyPbCoder : public AbstractCoder {

public:

    TinyPbCoder() {}

    ~TinyPbCoder() override {}

    void encode(const std::vector<AbstractProtocol::s_ptr>& messages, TcpBuffer::s_ptr out_buffer) override;

    void decode(std::vector<AbstractProtocol::s_ptr>& out_messages, TcpBuffer::s_ptr buffer) override;

private:

    static void encodeInt32(char * & buffer, int32_t value);
    static void encodeString(char * & buffer, const std::string& str);
    static int32_t decodeInt32(const std::vector<char>& buffer, int index, int end_index);
    static std::string decodeString(const std::vector<char>& buffer, int& index, int end_index);
    static std::string decodeString(const std::vector<char>& buffer, int& index, int len, int end_index);
    static bool parseMessage(std::shared_ptr<TinyPbProtocol>& message, const std::vector<char>& buffer, int start_index, int end_index);
    const char * encodeTinyPb(std::shared_ptr<TinyPbProtocol> message, int& len);


};


}




#endif //ROCKET_NET_TINYPB_CODER_H