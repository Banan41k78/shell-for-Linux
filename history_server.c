#include "protocol.h"
#include <unistd.h>
#include <stdio.h>
#include <string.h>

void run_history(int fd_hist, int fd_out) {
    char cmds[200][256];
    int n = 0;

    while (1) {
        Message msg;
        ssize_t r = read(fd_hist, &msg, sizeof(msg));
        if (r <= 0) break;

        if (msg.type == 3) {
            // отправить историю в output
            for (int i = 0; i < n; i++) {
                Message res;
                memset(&res, 0, sizeof(res));
                res.type = 1;
                snprintf(res.argv[0], sizeof(res.argv[0]), "%d: %.240s", i + 1, cmds[i]);
                write(fd_out, &res, sizeof(res));
            }
            if (n == 0) {
                Message res;
                memset(&res, 0, sizeof(res));
                res.type = 1;
                strcpy(res.argv[0], "(history empty)");
                write(fd_out, &res, sizeof(res));
            }
        } else {
            // сохранить команду
            char cmd[256] = "";
            for (int i = 0; i < msg.argc; i++) {
                strcat(cmd, msg.argv[i]);
                if (i + 1 < msg.argc) strcat(cmd, " ");
            }
            if (n < 200 && cmd[0]) {
                strcpy(cmds[n++], cmd);
            }
        }
    }
}
