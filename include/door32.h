#ifndef DOOR32_H
#define DOOR32_H

typedef struct {
    int comm_type;
    int socket_handle;
    int baud;

    char bbs_name[64];
    char user_name[64];
    char alias[64];

} door32_t;

extern door32_t g_door32;

int load_door32(const char *path);

#endif
