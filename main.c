#include "protocol.h"
#include <sys/wait.h>
#include <signal.h>

int ipc1[2], ipc2[2], pipe_out[2], pipe_hist[2];
sem_t *sem1, *sem2;

int main(void) {
    if (pipe(ipc1) != 0 || pipe(ipc2) != 0 || pipe(pipe_out) != 0 || pipe(pipe_hist) != 0) {
        perror("pipe");
        return 1;
    }

    sem_unlink("/myshell_ipc1");
    sem_unlink("/myshell_ipc2");
    sem1 = sem_open("/myshell_ipc1", O_CREAT, 0644, 1);
    sem2 = sem_open("/myshell_ipc2", O_CREAT, 0644, 1);
    if (sem1 == SEM_FAILED || sem2 == SEM_FAILED) {
        perror("sem_open");
        return 1;
    }

    pid_t pids[8];
    int npids = 0;
    pid_t pid;

    // s0
    if ((pid = fork()) == 0) {
        close(ipc1[1]); close(ipc2[0]); close(ipc2[1]); close(pipe_out[0]); close(pipe_hist[0]); close(pipe_hist[1]);
        run_s0(ipc1[0], pipe_out[1], sem1);
        _exit(0);
    }
    pids[npids++] = pid;

    // s1, s2, s3
    for (int i = 0; i < 3; i++) {
        if ((pid = fork()) == 0) {
            close(ipc1[0]); close(ipc1[1]); close(pipe_out[0]); close(pipe_hist[0]); close(pipe_hist[1]);
            run_noninteractive(i + 1, ipc2[0], pipe_out[1], sem2);
            _exit(0);
        }
        pids[npids++] = pid;
    }

    // history
    if ((pid = fork()) == 0) {
        close(ipc1[0]); close(ipc1[1]); close(ipc2[0]); close(ipc2[1]); close(pipe_out[0]); close(pipe_hist[1]);
        run_history(pipe_hist[0], pipe_out[1]);
        _exit(0);
    }
    pids[npids++] = pid;

    // output
    if ((pid = fork()) == 0) {
        close(ipc1[0]); close(ipc1[1]); close(ipc2[0]); close(ipc2[1]); close(pipe_out[1]); close(pipe_hist[0]); close(pipe_hist[1]);
        run_output(pipe_out[0]);
        _exit(0);
    }
    pids[npids++] = pid;

    // parent = input server
    close(ipc1[0]);
    close(ipc2[0]);
    close(pipe_out[0]);
    close(pipe_hist[0]);

    run_input_server(ipc1[1], ipc2[1], pipe_hist[1], pipe_out[1], sem1, sem2);

    // закрыть write-концы, чтобы серверы получили EOF
    close(ipc1[1]);
    close(ipc2[1]);
    close(pipe_hist[1]);
    close(pipe_out[1]);

    // принудительно завершить все дочерние процессы
    for (int i = 0; i < npids; i++) {
        kill(pids[i], SIGTERM);
    }
    for (int i = 0; i < npids; i++) {
        waitpid(pids[i], NULL, 0);
    }

    sem_close(sem1);
    sem_close(sem2);
    sem_unlink("/myshell_ipc1");
    sem_unlink("/myshell_ipc2");
    return 0;
}
