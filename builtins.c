#include "protocol.h"
#include <unistd.h>
#include <stdio.h>

int is_builtin(const char *cmd) {
    if (!cmd) return 0;
    const char *builtins[] = {"cd", "pwd", "echo", "exit", "history", "help", "export", "unset", "jobs", NULL};
    for (int i = 0; builtins[i]; i++) {
        if (strcmp(cmd, builtins[i]) == 0) return 1;
    }
    return 0;
}

int run_builtin(Message *msg) {
    if (msg->argc == 0) return 0;

    if (strcmp(msg->argv[0], "cd") == 0) {
        const char *dir = (msg->argc > 1) ? msg->argv[1] : getenv("HOME");
        if (chdir(dir) != 0) perror("cd");
        return 0;
    }
    if (strcmp(msg->argv[0], "pwd") == 0) {
        char cwd[1024];
        if (getcwd(cwd, sizeof(cwd))) printf("%s\n", cwd);
        else perror("pwd");
        return 0;
    }
    if (strcmp(msg->argv[0], "echo") == 0) {
        for (int i = 1; i < msg->argc; i++) {
            printf("%s", msg->argv[i]);
            if (i + 1 < msg->argc) printf(" ");
        }
        printf("\n");
        return 0;
    }
    if (strcmp(msg->argv[0], "export") == 0) {
        for (int i = 1; i < msg->argc; i++) {
            char *eq = strchr(msg->argv[i], '=');
            if (eq) {
                *eq = '\0';
                setenv(msg->argv[i], eq + 1, 1);
                *eq = '=';
            }
        }
        return 0;
    }
    if (strcmp(msg->argv[0], "unset") == 0) {
        for (int i = 1; i < msg->argc; i++) unsetenv(msg->argv[i]);
        return 0;
    }
    if (strcmp(msg->argv[0], "help") == 0) {
        printf("Builtins: cd pwd echo exit history help export unset jobs\n");
        return 0;
    }
    if (strcmp(msg->argv[0], "jobs") == 0) {
        printf("(jobs not implemented)\n");
        return 0;
    }
    return 0;
}
