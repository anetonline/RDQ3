#include "../include/rdq3.h"

int rdq3_apply_local_identity(Door32 *door, int argc, char **argv) {
    int i;
    if (!door) return 0;

    for (i = 1; i < argc; ++i) {
        if ((strcmp(argv[i], "--user") == 0 || strcmp(argv[i], "-u") == 0) && i + 1 < argc) {
            snprintf(door->user_name, sizeof(door->user_name), "%s", argv[i + 1]);
            door->local = 1;
            return 1;
        }
        if ((strcmp(argv[i], "--bbs") == 0 || strcmp(argv[i], "-b") == 0) && i + 1 < argc) {
            snprintf(door->bbs_name, sizeof(door->bbs_name), "%s", argv[i + 1]);
            door->local = 1;
        }
    }
    return 0;
}
