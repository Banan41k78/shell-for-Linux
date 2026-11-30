#include "protocol.h"
#include <unistd.h>
#include <stdio.h>
#include <string.h>

#define MAX_JOBS 64

typedef struct {
    int pid;
    char cmd[256];
    int active;
} Job;

static Job jobs[MAX_JOBS];
static int njobs = 0;

void run_output(int fd_out) {
    while (1) {
        Message msg;
        ssize_t r = read(fd_out, &msg, sizeof(msg));
        if (r <= 0) break;

        if (msg.type == 1) {
            if (msg.pid > 0) {
                // сохранить фоновую задачу
                if (njobs < MAX_JOBS) {
                    jobs[njobs].pid = msg.pid;
                    strncpy(jobs[njobs].cmd, msg.argv[0], sizeof(jobs[njobs].cmd)-1);
                    jobs[njobs].cmd[sizeof(jobs[njobs].cmd)-1] = '\0';
                    jobs[njobs].active = 1;
                    njobs++;
                }
            }
            if (msg.argv[0][0]) printf("%s\n", msg.argv[0]);
        } else if (msg.type == 2) {
            fprintf(stderr, "%s\n", msg.argv[0]);
        } else if (msg.type == 4) {
            // печать списка jobs
            int any = 0;
            for (int i = 0; i < njobs; i++) {
                if (jobs[i].active) {
                    printf("[%d] %d %s\n", i + 1, jobs[i].pid, jobs[i].cmd);
                    any = 1;
                }
            }
            if (!any) printf("(no jobs)\n");
        }
        fflush(stdout);
    }
}
