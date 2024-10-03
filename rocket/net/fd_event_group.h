#ifndef ROCKET_NET_FD_EVENT_GROUP_H
#define ROCKET_NET_FD_EVENT_GROUP_H

#include <vector>
#include "rocket/net/fd_event.h"
#include "rocket/common/log.h"
#include "rocket/common/mutex.h"


namespace rocket {
    
class FdEventGroup {

public:

    FdEventGroup(int size);
    ~FdEventGroup();

    FdEvent* getFdEvent(int fd);

public:
    static FdEventGroup* GetFdEventGroup();


private:
    int m_size {0};
    Mutex m_mutex;

    std::vector<FdEvent*> m_fds_group; //fd组



};




}





#endif //ROCKET_NET_FD_EVENT_GROUP_H