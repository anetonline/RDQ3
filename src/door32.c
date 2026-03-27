#include "../include/rdq3.h"

static void copy_trunc(char *dst, size_t dstsz, const char *src) {
    size_t i;

    if (!dst || dstsz == 0) return;

    if (!src) {
        dst[0] = 0;
        return;
    }

    for (i = 0; i + 1 < dstsz && src[i]; ++i)
        dst[i] = src[i];

    dst[i] = 0;
}

int door32_init(Door32 *d, const char *drop_path) {
    memset(d, 0, sizeof(*d));
    d->in = stdin;
    d->out = stdout;
    d->local = 1;
    d->node = 1;
    d->cols = 80;
    d->rows = 25;
    d->sec_level = 0;
    copy_trunc(d->user_name, sizeof(d->user_name), "LocalUser");
    copy_trunc(d->bbs_name, sizeof(d->bbs_name), "Local BBS");

    if (!drop_path || !*drop_path) return 1;

    FILE *fp = fopen(drop_path, "r");
    if (!fp) return 1;

    char lines[16][256];
    int i;
    memset(lines, 0, sizeof(lines));
    for (i = 0; i < 16; ++i) {
        if (!fgets(lines[i], sizeof(lines[i]), fp)) break;
        trim_newline(lines[i]);
    }
    fclose(fp);

    if (lines[0][0]) d->node = atoi(lines[0]);
    if (lines[9][0]) d->rows = atoi(lines[9]);
    if (lines[10][0]) d->cols = atoi(lines[10]);
    if (lines[11][0]) copy_trunc(d->bbs_name, sizeof(d->bbs_name), lines[11]);

    /* Prefer alias/handle line when present; fallback to real name */
    if (lines[6][0]) copy_trunc(d->user_name, sizeof(d->user_name), lines[6]);
    else if (lines[5][0]) copy_trunc(d->user_name, sizeof(d->user_name), lines[5]);

    d->local = 0;
    return 1;
}


void door32_close(Door32 *d) {
    (void)d;
}
