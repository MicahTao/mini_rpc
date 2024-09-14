#include "rocket/net/wakeup_fd_event.h"
#include "rocket/common/log.h"
#include <unistd.h>

namespace rocket {

void WakeupFdEvent::wakeup() {
    char buf[8] = {'a'};
    int rt = write(m_fd, buf, sizeof(buf));
    if (rt != sizeof(buf)) {
        ERRORLOG("write to wakeup fd failed, rt=%d, fd=%d", rt, m_fd);
    }
    DEBUGLOG("write to wakeup fd success, fd=%d", m_fd);
}



}