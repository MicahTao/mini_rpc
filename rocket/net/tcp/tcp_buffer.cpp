#include <cstring>
// #include <memory>
#include "rocket/net/tcp/tcp_buffer.h"
#include "rocket/common/log.h"

namespace rocket {


TcpBuffer::TcpBuffer(int size): m_buffer_size(size) {
    m_buffer.resize(size);
}

TcpBuffer::~TcpBuffer() {}

int TcpBuffer::readableBytes() {
    return writeIndex() - readIndex();
}

int TcpBuffer::writeableBytes() {
    return m_buffer.size() - writeIndex();
}

int TcpBuffer::readIndex() {
    return m_read_index;
}

int TcpBuffer::writeIndex() {
    return m_write_index;
}

void TcpBuffer::writeToBuffer(const char* data, int size) {
    if (writeableBytes() < size) {
        int new_size = (int)(1.5 * (writeIndex() + size));
        resizeBuffer(new_size);
    }
    memcpy(m_buffer.data() + writeIndex(), data, size);
    moveWriteIndex(size);
}


void TcpBuffer::readFromBuffer(std::vector<char>& data, int size) {
    if (readableBytes() < size) {
        return;
    }
    data.resize(size);
    memcpy(data.data(), m_buffer.data() + readIndex(), size);
    moveReadIndex(size);
}

void TcpBuffer::resizeBuffer(int size) {
    m_buffer.resize(size);
    m_buffer_size = size;
    adjustBuffer();
}

void TcpBuffer::adjustBuffer() {
    if (writeIndex() < m_buffer_size && readIndex() <= writeIndex()) {
        memcpy(m_buffer.data(), m_buffer.data() + readIndex(), readableBytes());
    } else {
        // normally, this should not happen
        ERRORLOG("adjust buffer error, read index[%d] is greater than write index[%d], and now buffer size[%d]", readIndex(), writeIndex(), m_buffer_size);
        return;
    }
    m_read_index = 0;
    m_write_index = readableBytes();

}

void TcpBuffer::moveReadIndex(int size) {
    m_read_index += size;
    adjustBuffer();
}

void TcpBuffer::moveWriteIndex(int size) {
    m_write_index += size;
    adjustBuffer();
}
}