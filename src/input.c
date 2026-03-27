#include "../include/rdq3.h"

void rdq3_readline(Door32 *door, char *buf, size_t bufsz) {
    size_t len = 0;
    int ch;

    if (!buf || bufsz == 0) return;
    buf[0] = 0;

    if (!door || !door->in) {
        if (fgets(buf, (int)bufsz, stdin)) trim_newline(buf);
        return;
    }

    for (;;) {
        ch = fgetc(door->in);
        if (ch == EOF) break;

        if (ch == '\r') {
            int next = fgetc(door->in);
            if (next != '\n' && next != EOF) ungetc(next, door->in);
            break;
        }
        if (ch == '\n') break;

        if (ch == 8 || ch == 127) {
            if (len > 0) {
                len--;
                buf[len] = 0;
                if (door->out) {
                    fputs("\b \b", door->out);
                    fflush(door->out);
                }
            }
            continue;
        }

        if (ch >= 32 && ch <= 126) {
            if (len + 1 < bufsz) {
                buf[len++] = (char)ch;
                buf[len] = 0;
                if (door->out) {
                    fputc(ch, door->out);
                    fflush(door->out);
                }
            }
        }
    }

    buf[len] = 0;
}
