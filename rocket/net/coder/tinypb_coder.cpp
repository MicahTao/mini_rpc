
#include <vector>
#include <string.h>
#include <arpa/inet.h>
#include <stdexcept>
#include "rocket/common/log.h"
#include "rocket/common/util.h"
#include "rocket/net/coder/tinypb_coder.h"
#include "rocket/net/coder/tinypb_protocol.h"

namespace rocket {

int32_t TinyPbCoder::decodeInt32(const std::vector<char>& buffer, int index, int end_index) {
    if (index + sizeof(int32_t) > end_index) {
        throw std::out_of_range("decodeInt32 out of range");
    }
    return getInt32FromBytes(&buffer[index]);
}

std::string TinyPbCoder::decodeString(const std::vector<char>& buffer, int& index, int len, int end_index) {
    if (index + len > end_index) {
        throw std::out_of_range("decodeString out of range");
    }
    index += len;
    return std::string(&buffer[index - len], len);
}

std::string TinyPbCoder::decodeString(const std::vector<char>& buffer, int& index, int end_index) {
    int32_t len = decodeInt32(buffer, index, end_index);
    index += sizeof(int32_t);
    if (index + len > end_index) {
        throw std::out_of_range("decodeString out of range");
    }
    index += len;
    return std::string(&buffer[index - len], len);
}

bool TinyPbCoder::parseMessage(std::shared_ptr<TinyPbProtocol>& message, const std::vector<char>& buffer, int start_index, int end_index) {
    try {
        int cur_index = start_index + sizeof(char) + sizeof(message->m_pk_len);
        message->m_msg_id = decodeString(buffer, cur_index, end_index);
        message->m_msg_id_len = message->m_msg_id.length();
        DEBUGLOG("msg_id: %s", message->m_msg_id.c_str());

        message->m_method_name = decodeString(buffer, cur_index, end_index);
        message->m_method_name_len = message->m_method_name.length();
        DEBUGLOG("method_name: %s", message->m_method_name.c_str());

        message->m_err_code = decodeInt32(buffer, cur_index, end_index);
        cur_index += sizeof(int32_t);
        
        message->m_err_info = decodeString(buffer, cur_index, end_index);
        message->m_err_info_len = message->m_err_info.length();
        DEBUGLOG("err_info: %s", message->m_err_info.c_str());

        int pb_data_len = message->m_pk_len - message->m_msg_id_len - message->m_method_name_len - message->m_err_info_len - 2 - 24;
        message->m_pb_data = decodeString(buffer, cur_index, pb_data_len, end_index);
        
        message->parse_success = true;
        return true;

    } catch (const std::out_of_range& e) {
        message->parse_success = false;
        ERRORLOG("parseMessage out of range: %s", e.what());
        return false;
    }
}

void TinyPbCoder::decode(std::vector<AbstractProtocol::s_ptr>& out_messages, TcpBuffer::s_ptr buffer) {
    while (true) {
        std::vector<char> tmp = buffer->getBuffer();
        int start_index = buffer->readIndex();
        int end_index = -1;
        int pk_len = 0;
        bool parse_success = false;
        int i = 0;

        for (i = start_index; i < buffer->writeIndex(); i++) {
            if (tmp[i] == TinyPbProtocol::PB_START) {
                try {
                    pk_len = decodeInt32(tmp, i + 1, buffer->writeIndex() - 1);
                } catch (const std::out_of_range& e) {
                    DEBUGLOG("decode pk len error: %s", e.what());
                    continue;
                }
                DEBUGLOG("pk_len = %d", pk_len);
                int j = i - 1 + pk_len;
                if (j >= buffer->writeIndex()) {
                    continue;
                }
                if (tmp[j] == TinyPbProtocol::PB_END) {
                    start_index = i;
                    end_index = j;
                    parse_success = true;
                    break;
                }
            }
        }

        if (i >= buffer->writeIndex()) {
            DEBUGLOG("decode end, read all buffer");
            return;
        }

        if (parse_success) {
            buffer->moveReadIndex(end_index - start_index + 1);
            std::shared_ptr<TinyPbProtocol> msg = std::make_shared<TinyPbProtocol>();
            msg->m_pk_len = pk_len;
            if (parseMessage(msg, tmp, start_index, end_index)) {
                out_messages.push_back(msg);
            }
        }
    }
}



void TinyPbCoder::encode(const std::vector<AbstractProtocol::s_ptr>& messages, TcpBuffer::s_ptr out_buffer) {
    for (auto& msg : messages) {
        auto tinypb_msg = std::dynamic_pointer_cast<TinyPbProtocol>(msg);
        int len = 0;
        const char * data = encodeTinyPb(tinypb_msg, len);
        if (data && len > 0) {
            out_buffer->writeToBuffer(data, len);
        }
        if (data) {
            delete[] data;
            data = nullptr;
        }
    }
}

void TinyPbCoder::encodeInt32(char * & buffer, int32_t value) {
    int32_t value_net = htonl(value);
    memcpy(buffer, &value_net, sizeof(value_net));
    buffer += sizeof(value_net);
}

void TinyPbCoder::encodeString(char * & buffer, const std::string& str) {
    int32_t length = str.length();
    encodeInt32(buffer, length);
    if (length > 0) {
        memcpy(buffer, str.data(), length);
        buffer += length;
    }
}

const char * TinyPbCoder::encodeTinyPb(std::shared_ptr<TinyPbProtocol> message, int& len) {
    if (message->m_msg_id.empty()) {
        message->setMsgId("123456789");
    }
    DEBUGLOG("msg_id = %s", message->m_msg_id.c_str());

    int pk_len = 2 + 24 +message->m_msg_id.length() + message->m_method_name.length() + message->m_err_info.length() + message->m_pb_data.length();
    DEBUGLOG("pk_len = %d", pk_len);

    char * buf = new char[pk_len];
    char * tmp = buf;

    *tmp = TinyPbProtocol::PB_START; // Start
    tmp++;

    encodeInt32(tmp, pk_len);

    encodeString(tmp, message->m_msg_id);

    encodeString(tmp, message->m_method_name);

    encodeInt32(tmp, message->m_err_code);

    encodeString(tmp, message->m_err_info);

    if (!message->m_pb_data.empty()) {
        memcpy(tmp, message->m_pb_data.data(), message->m_pb_data.length());
        tmp += message->m_pb_data.length();
    }

    encodeInt32(tmp, 1);

    *tmp = TinyPbProtocol::PB_END; // End

    message->m_pk_len = pk_len;
    message->m_msg_id_len = message->m_msg_id.length();
    message->m_method_name_len = message->m_method_name.length();
    message->m_err_info_len = message->m_err_info.length();
    message->parse_success = true;

    len = pk_len;

    DEBUGLOG("encodeTinyPb message[%s] len = %d", message->m_msg_id.c_str(), len);

    return buf;
}



}