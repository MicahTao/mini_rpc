#ifndef ROCKET_NET_TCP_TCP_BUFFER_H
#define ROCKET_NET_TCP_TCP_BUFFER_H

#include <memory>
#include <vector>


namespace rocket {

class TcpBuffer {

public:
    typedef std::shared_ptr<TcpBuffer> s_ptr;

public:
    TcpBuffer(int size);
    ~TcpBuffer();

    int readableBytes();
    int writeableBytes();

    int readIndex();
    int writeIndex();

    void writeToBuffer(const char* data, int size);
    void readFromBuffer(std::vector<char>& data, int size);

    void resizeBuffer(int size);

    void adjustBuffer();

    void moveReadIndex(int size);
    void moveWriteIndex(int size);

    std::vector<char> getBuffer() { return m_buffer; }


private:

    std::vector<char> m_buffer;

    int m_read_index {0};
    int m_write_index {0};
    int m_buffer_size {0};


};


}





#endif // ROCKET_NET_TCP_TCP_BUFFER_H_