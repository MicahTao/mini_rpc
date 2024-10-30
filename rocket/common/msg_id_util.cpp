#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include "rocket/common/msg_id_util.h"
#include "rocket/common/log.h"

namespace rocket {

static int g_msg_id_length = 20;
static int g_random_fd = -1;

static thread_local std::string t_msg_id_no;
static thread_local std::string t_max_msg_id_no;

std::string MsgIdUtil::GenMsgId() {
    if (t_msg_id_no.empty() || t_msg_id_no == t_max_msg_id_no) {
        if (g_random_fd < 0) {
            g_random_fd = open("/dev/urandom", O_RDONLY);
        }
        std::string res(g_msg_id_length, 0);
        if ((read(g_random_fd, &res[0], g_msg_id_length)) != g_msg_id_length) {
            ERRORLOG("read /dev/urandom failed");
            return "";
        }
        for (auto &c : res) {
            c = '0' + (c % 10);
            t_max_msg_id_no += '9';
        }
        t_msg_id_no = res;
    } else {
        int i = t_msg_id_no.size() - 1;
        while (i >= 0 && t_msg_id_no[i] == '9') {
            t_msg_id_no[i] = '0';
            --i;
        }
    }
    return t_msg_id_no;

}


}