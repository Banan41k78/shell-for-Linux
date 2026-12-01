#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <fcntl.h>
#include <semaphore.h>

typedef struct {
    int type;          // 0=команда, 1=результат, 2=ошибка, 3=запрос истории, 4=запрос jobs
    int interactive;   // 1=интерактивная
    int background;    // 1=фоновая (&)
    int argc;          // количество аргументов
    int pid;           // pid процесса (для jobs)
    char argv[16][256];// аргументы
    char infile[256];  // для <
    char outfile[256]; // для > или >>
    int append;        // 1 для >>
} Message;

void parse_line(const char *line, Message *msg);
int is_builtin(const char *cmd);
int run_builtin(Message *msg);

int split_by_semicolon(char *buf, char **segments, int max);
int split_pipeline(char *buf, char **cmds, int max);

int create_ipc(int ipc1[2], int ipc2[2], int pipe_out[2], int pipe_hist[2]);
int create_semaphores(sem_t **sem1, sem_t **sem2);
void close_ipc_read_ends(int ipc1[2], int ipc2[2], int pipe_out[2], int pipe_hist[2]);
void close_ipc_write_ends(int ipc1[2], int ipc2[2], int pipe_out[2], int pipe_hist[2]);
void destroy_semaphores(sem_t *sem1, sem_t *sem2);

void run_input_server(int fd_ipc1, int fd_ipc2, int fd_hist, int fd_out, sem_t *sem1, sem_t *sem2);
void run_s0(int fd_ipc1, int fd_out, sem_t *sem);
void run_noninteractive(int id, int fd_ipc2, int fd_out, sem_t *sem);
void run_history(int fd_hist, int fd_out);
void run_output(int fd_out);

#endif

