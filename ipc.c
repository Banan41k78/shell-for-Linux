#include "protocol.h"

int create_ipc(int ipc1[2], int ipc2[2], int pipe_out[2], int pipe_hist[2]) {
    if (pipe(ipc1) != 0 || pipe(ipc2) != 0 ||
        pipe(pipe_out) != 0 || pipe(pipe_hist) != 0) {
        perror("pipe");
        return -1;
    }
    return 0;
}

int create_semaphores(sem_t **sem1, sem_t **sem2) {
    sem_unlink("/myshell_ipc1");
    sem_unlink("/myshell_ipc2");

    *sem1 = sem_open("/myshell_ipc1", O_CREAT, 0644, 1);
    if (*sem1 == SEM_FAILED) {
        perror("sem_open /myshell_ipc1");
        return -1;
    }

    *sem2 = sem_open("/myshell_ipc2", O_CREAT, 0644, 1);
    if (*sem2 == SEM_FAILED) {
        perror("sem_open /myshell_ipc2");
        sem_close(*sem1);
        sem_unlink("/myshell_ipc1");
        return -1;
    }

    return 0;
}

void close_ipc_read_ends(int ipc1[2], int ipc2[2], int pipe_out[2], int pipe_hist[2]) {
    close(ipc1[0]);
    close(ipc2[0]);
    close(pipe_out[0]);
    close(pipe_hist[0]);
}

void close_ipc_write_ends(int ipc1[2], int ipc2[2], int pipe_out[2], int pipe_hist[2]) {
    close(ipc1[1]);
    close(ipc2[1]);
    close(pipe_hist[1]);
    close(pipe_out[1]);
}

void destroy_semaphores(sem_t *sem1, sem_t *sem2) {
    sem_close(sem1);
    sem_close(sem2);
    sem_unlink("/myshell_ipc1");
    sem_unlink("/myshell_ipc2");
}
