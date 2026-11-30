#include "protocol.h"
#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/wait.h>

static void apply_redirections(Message *msg) {
    if (msg->infile[0]) {
        int fd = open(msg->infile, O_RDONLY);
        if (fd >= 0) { dup2(fd, STDIN_FILENO); close(fd); }
    }
    if (msg->outfile[0]) {
        int flags = O_WRONLY | O_CREAT | (msg->append ? O_APPEND : O_TRUNC);
        int fd = open(msg->outfile, flags, 0644);
        if (fd >= 0) { dup2(fd, STDOUT_FILENO); close(fd); }
    }
}

void run_noninteractive(int id, int fd_ipc2, int fd_out, sem_t *sem) {
    (void)sem;
    while (1) {
        Message msg;
        ssize_t r = read(fd_ipc2, &msg, sizeof(msg));
        if (r <= 0) break;

        if (msg.argc > 0 && strcmp(msg.argv[0], "cd") == 0) {
            const char *dir = (msg.argc > 1) ? msg.argv[1] : getenv("HOME");
            if (chdir(dir) != 0) perror("cd");
            continue;
        }

        pid_t pid = fork();
        if (pid == 0) {
            apply_redirections(&msg);
            char *argv[17];
            for (int i = 0; i < msg.argc; i++) argv[i] = msg.argv[i];
            argv[msg.argc] = NULL;
            execvp(msg.argv[0], argv);
            perror("execvp");
            _exit(1);
        } else if (pid > 0) {
            if (!msg.background) {
                waitpid(pid, NULL, 0);
            } else {
                Message res;
                memset(&res, 0, sizeof(res));
                res.type = 1;
                res.pid = pid;
                write(fd_out, &res, sizeof(res));
            }
        }
    }
}
