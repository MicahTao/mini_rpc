

#include "rocket/net/io_thread_group.h"

namespace rocket {

IOThreadGroup::IOThreadGroup(int size): m_size(size) {
    for (size_t i = 0; i < size; ++i) {
        m_io_thread_group.push_back(new IOThread());
    }
}


IOThreadGroup::~IOThreadGroup() {}

void IOThreadGroup::start() {
    for (size_t i = 0; i < m_io_thread_group.size(); ++i) {
        m_io_thread_group[i]->start();
    }
}

void IOThreadGroup::join() {
    for (size_t i = 0; i < m_io_thread_group.size(); ++i) {
        m_io_thread_group[i]->join();
    }
}

IOThread* IOThreadGroup::getIOThread() {
    if (m_index == m_io_thread_group.size() || m_index < 0) {
        m_index = 0;
    }
    return m_io_thread_group[m_index++];
}
}