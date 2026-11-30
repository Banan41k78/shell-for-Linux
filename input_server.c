#include "protocol.h"
#include <unistd.h>
#include <stdio.h>
#include <string.h>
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

static void run_one_command(char *cmd) {
    Message msg;
    parse_line(cmd, &msg);
    if (msg.argc == 0) return;

    if (is_builtin(msg.argv[0])) {
        if (strcmp(msg.argv[0], "exit") == 0) {
            // handled by caller
        }
        run_builtin(&msg);
        return;
    }

    // внешняя команда — локально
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
        if (!msg.background) waitpid(pid, NULL, 0);
    }
}

static void run_pipeline(char **cmds, int n) {
    // если есть встроенные — выполняем последовательно без pipe
    int has_builtin = 0;
    for (int i = 0; i < n; i++) {
        Message m;
        parse_line(cmds[i], &m);
        if (m.argc > 0 && is_builtin(m.argv[0])) has_builtin = 1;
    }
    if (has_builtin || n < 2) {
        for (int i = 0; i < n; i++) run_one_command(cmds[i]);
        return;
    }

    int fd_pipe[2];
    if (pipe(fd_pipe) != 0) { perror("pipe"); return; }

    pid_t pids[2];
    for (int i = 0; i < n; i++) {
        pids[i] = fork();
        if (pids[i] == 0) {
            if (i == 0) {
                dup2(fd_pipe[1], STDOUT_FILENO);
            } else {
                dup2(fd_pipe[0], STDIN_FILENO);
            }
            close(fd_pipe[0]);
            close(fd_pipe[1]);

            Message msg;
            parse_line(cmds[i], &msg);
            apply_redirections(&msg);
            char *argv[17];
            for (int j = 0; j < msg.argc; j++) argv[j] = msg.argv[j];
            argv[msg.argc] = NULL;
            execvp(msg.argv[0], argv);
            perror("execvp");
            _exit(1);
        }
    }
    close(fd_pipe[0]);
    close(fd_pipe[1]);
    for (int i = 0; i < n; i++) waitpid(pids[i], NULL, 0);
}

void run_input_server(int fd_ipc1, int fd_ipc2, int fd_hist, int fd_out, sem_t *sem1, sem_t *sem2) {
    char line[1024];

    while (1) {
        char cwd[1024];
        if (getcwd(cwd, sizeof(cwd))) printf("%s $ ", cwd);
        else printf("<myshell> ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) break;

        // проверка лимитов
        int sc = 0, pc = 0;
        for (char *p = line; *p; p++) { if (*p == ';') sc++; if (*p == '|') pc++; }
        if (sc > 1 || pc > 1) {
            fprintf(stderr, "error: max 2 commands via ';' or '|'\n");
            continue;
        }

        // история — сохраняем исходную строку
        Message hmsg;
        memset(&hmsg, 0, sizeof(hmsg));
        hmsg.type = 0;
        hmsg.argc = 1;
        strncpy(hmsg.argv[0], line, 255);
        char *nl = strchr(hmsg.argv[0], '\n');
        if (nl) *nl = '\0';
        write(fd_hist, &hmsg, sizeof(hmsg));

        char buf[1024];
        strncpy(buf, line, sizeof(buf) - 1);
        buf[sizeof(buf) - 1] = '\0';

        char *segments[2];
        int nseg = split_by_semicolon(buf, segments, 2);
        if (nseg == 0) continue;

        int exit_requested = 0;
        for (int s = 0; s < nseg; s++) {
            char *cmds[2];
            int ncmd = split_pipeline(segments[s], cmds, 2);
            if (ncmd == 0) continue;

            if (ncmd > 1) {
                run_pipeline(cmds, ncmd);
            } else {
                Message msg;
                parse_line(cmds[0], &msg);
                if (msg.argc == 0) continue;

                if (is_builtin(msg.argv[0])) {
                    if (strcmp(msg.argv[0], "exit") == 0) { exit_requested = 1; break; }
                    if (strcmp(msg.argv[0], "jobs") == 0) {
                        Message req;
                        memset(&req, 0, sizeof(req));
                        req.type = 4;
                        write(fd_out, &req, sizeof(req));
                        continue;
                    }
                    if (strcmp(msg.argv[0], "history") == 0) {
                        Message req;
                        memset(&req, 0, sizeof(req));
                        req.type = 3;
                        write(fd_hist, &req, sizeof(req));
                        continue;
                    }

                    int saved_stdin = -1, saved_stdout = -1;
                    if (msg.infile[0]) {
                        saved_stdin = dup(STDIN_FILENO);
                        int fd = open(msg.infile, O_RDONLY);
                        if (fd >= 0) { dup2(fd, STDIN_FILENO); close(fd); }
                    }
                    if (msg.outfile[0]) {
                        saved_stdout = dup(STDOUT_FILENO);
                        int flags = O_WRONLY | O_CREAT | (msg.append ? O_APPEND : O_TRUNC);
                        int fd = open(msg.outfile, flags, 0644);
                        if (fd >= 0) { dup2(fd, STDOUT_FILENO); close(fd); }
                    }
                    run_builtin(&msg);
                    if (saved_stdin >= 0) { dup2(saved_stdin, STDIN_FILENO); close(saved_stdin); }
                    if (saved_stdout >= 0) { dup2(saved_stdout, STDOUT_FILENO); close(saved_stdout); }

                    if (strcmp(msg.argv[0], "cd") == 0) {
                        const char *dir = (msg.argc > 1) ? msg.argv[1] : getenv("HOME");
                        Message cmsg;
                        memset(&cmsg, 0, sizeof(cmsg));
                        cmsg.argc = 2;
                        strcpy(cmsg.argv[0], "cd");
                        if (dir) strcpy(cmsg.argv[1], dir);
                        sem_wait(sem1);
                        write(fd_ipc1, &cmsg, sizeof(cmsg));
                        sem_post(sem1);
                        sem_wait(sem2);
                        write(fd_ipc2, &cmsg, sizeof(cmsg));
                        sem_post(sem2);
                    }
                    continue;
                }

                // внешняя одиночная команда — через серверы
                if (msg.background) {
                    sem_wait(sem2);
                    write(fd_ipc2, &msg, sizeof(msg));
                    sem_post(sem2);
                } else {
                    sem_wait(sem1);
                    write(fd_ipc1, &msg, sizeof(msg));
                    sem_post(sem1);
                }
            }
        }
        if (exit_requested) break;
    }
}
