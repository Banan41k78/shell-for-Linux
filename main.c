#include "protocol.h"
#include <sys/wait.h>
#include <signal.h>

int ipc1[2], ipc2[2], pipe_out[2], pipe_hist[2];
sem_t *sem1, *sem2;

int main(void) {
    if (create_ipc(ipc1, ipc2, pipe_out, pipe_hist) != 0) {
        return 1;
    }

    if (create_semaphores(&sem1, &sem2) != 0) {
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
    close_ipc_read_ends(ipc1, ipc2, pipe_out, pipe_hist);

    run_input_server(ipc1[1], ipc2[1], pipe_hist[1], pipe_out[1], sem1, sem2);

    // закрыть write-концы, чтобы серверы получили EOF
    close_ipc_write_ends(ipc1, ipc2, pipe_out, pipe_hist);

    // принудительно завершить все дочерние процессы
    for (int i = 0; i < npids; i++) {
        kill(pids[i], SIGTERM);
    }
    for (int i = 0; i < npids; i++) {
        waitpid(pids[i], NULL, 0);
    }

    destroy_semaphores(sem1, sem2);
    return 0;
}
