#include "protocol.h"

void parse_line(const char *line, Message *msg) {
    memset(msg, 0, sizeof(*msg));
    char buf[1024];
    strncpy(buf, line, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    char *nl = strchr(buf, '\n');
    if (nl) *nl = '\0';

    char *tokens[64];
    int ntok = 0;
    char *tok = strtok(buf, " \t");
    while (tok && ntok < 64) {
        tokens[ntok++] = tok;
        tok = strtok(NULL, " \t");
    }

    int argc = 0;
    for (int i = 0; i < ntok; i++) {
        if (strcmp(tokens[i], ">") == 0) {
            if (i + 1 < ntok) strcpy(msg->outfile, tokens[++i]);
            msg->append = 0;
        } else if (strcmp(tokens[i], ">>") == 0) {
            if (i + 1 < ntok) strcpy(msg->outfile, tokens[++i]);
            msg->append = 1;
        } else if (strcmp(tokens[i], "<") == 0) {
            if (i + 1 < ntok) strcpy(msg->infile, tokens[++i]);
        } else if (strcmp(tokens[i], "&") == 0) {
            msg->background = 1;
        } else {
            if (argc < 16) strcpy(msg->argv[argc++], tokens[i]);
        }
    }
    msg->argc = argc;
    msg->type = 0;
    msg->interactive = 0;
}

int split_by_semicolon(char *buf, char **segments, int max) {
    int n = 0;
    char *start = buf;
    char *p = buf;
    while (*p) {
        if (*p == ';') {
            *p = '\0';
            if (n < max) segments[n++] = start;
            start = p + 1;
        }
        p++;
    }
    if (n < max && *start) segments[n++] = start;
    return n;
}

int split_pipeline(char *buf, char **cmds, int max) {
    int n = 0;
    char *start = buf;
    char *p = buf;
    while (*p) {
        if (*p == '|') {
            *p = '\0';
            if (n < max) cmds[n++] = start;
            start = p + 1;
        }
        p++;
    }
    if (n < max && *start) cmds[n++] = start;
    return n;
}
