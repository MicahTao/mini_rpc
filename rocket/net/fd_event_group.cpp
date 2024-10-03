#include "rocket/net/fd_event_group.h"
#include "rocket/common/log.h"
#include "rocket/common/mutex.h"

namespace rocket {

static FdEventGroup* g_fd_event_group = NULL;

FdEventGroup::FdEventGroup(int size): m_size(size) {
    for (int i = 0; i < m_size; ++i) {
        m_fds_group.push_back(new FdEvent(i));
    }
}


FdEventGroup::~FdEventGroup() {
    for (int i = 0; i < m_size; ++i) {
        delete m_fds_group[i];
        m_fds_group[i] = NULL;
    }
    DEBUGLOG("FdEventGroup::~FdEventGroup()")
}

FdEvent* FdEventGroup::getFdEvent(int fd) {
    if (fd < 0) {
        ERRORLOG("fd < 0");
        return NULL;
    } 
    ScopeMutex<Mutex> lock(m_mutex);
    if (fd >= m_size) {
        for (int i = m_size; i < 2 * fd; ++i) {
            m_fds_group.push_back(new FdEvent(i));
        }
        m_size = 2 * fd;
    }
    lock.unlock();
    return m_fds_group[fd];

}

FdEventGroup* FdEventGroup::GetFdEventGroup() {
    if (g_fd_event_group == NULL) {
        g_fd_event_group = new FdEventGroup(128);
    }
    return g_fd_event_group;
}



}