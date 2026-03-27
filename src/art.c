#include "../include/rdq3.h"

static int cfg_ansi_enabled_local(void) {
    FILE *fp = fopen("cfg/rdq3.cfg", "r");
    char line[256];
    int enabled = 1;

    if (!fp) return 1;

    while (fgets(line, sizeof(line), fp)) {
        trim_newline(line);
        if (strncmp(line, "ansi_enabled=", 13) == 0) {
            enabled = atoi(line + 13) ? 1 : 0;
            break;
        }
    }

    fclose(fp);
    return enabled;
}

static int file_exists_local(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    fclose(fp);
    return 1;
}

static int pipe_code_to_ansi(int code) {
    switch (code) {
        case 0:  return 0;   /* reset */
        case 1:  return 30;  /* black */
        case 2:  return 34;  /* blue */
        case 3:  return 32;  /* green */
        case 4:  return 36;  /* cyan */
        case 5:  return 31;  /* red */
        case 6:  return 35;  /* magenta */
        case 7:  return 33;  /* brown/yellow */
        case 8:  return 90;  /* dark gray */
        case 9:  return 37;  /* light gray */
        case 10: return 92;  /* light green */
        case 11: return 94;  /* light blue */
        case 12: return 96;  /* light cyan */
        case 13: return 91;  /* light red */
        case 14: return 95;  /* light magenta */
        case 15: return 97;  /* white */
        case 16: return 93;  /* light yellow */
        case 18: return 90;  /* dark gray / common control marker */
        default: return -1;
    }
}

static void emit_ansi_code(int ansi) {
    if (ansi < 0) return;
    if (ansi == 0) {
        fputs("\x1b[0m", stdout);
    } else {
        printf("\x1b[%dm", ansi);
    }
}

static int is_pipe_code_term_char(int ch) {
    return isdigit((unsigned char)ch) || ch == ' ' || ch == '\t' || ch == ')' || ch == '\r' || ch == '\n';
}

static void show_ans_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return;

    int ch;
    while ((ch = fgetc(fp)) != EOF) {
        /*
         * Support real ANSI escapes as-is.
         * If the file already contains ESC sequences, just print them.
         */
        if (ch != '|') {
            putchar(ch);
            fflush(stdout);
            continue;
        }

        /*
         * Pipe-code parser:
         * - reads one or two digits after '|'
         * - ignores whitespace between pipe code tokens in the file
         * - preserves normal text immediately following the token
         *
         * Examples handled:
         *   |15 white
         *   |10text
         *   |151|08) |10text
         *
         * Interpretation:
         *   code is the first 1-2 digits after '|'
         *   if there is a third digit immediately after the second digit,
         *   we leave it as literal text so sequences like |151 work naturally
         *   as |15 followed by literal '1'
         */

        int c1 = fgetc(fp);
        if (c1 == EOF) {
            putchar('|');
            break;
        }

        if (!isdigit((unsigned char)c1)) {
            putchar('|');
            putchar(c1);
            continue;
        }

        int code = c1 - '0';
        int c2 = fgetc(fp);

        if (c2 != EOF && isdigit((unsigned char)c2)) {
            code = code * 10 + (c2 - '0');

            /*
             * If there is a third digit immediately after the two-digit code,
             * push it back so it prints as literal text.
             */
            int c3 = fgetc(fp);
            if (c3 != EOF && isdigit((unsigned char)c3)) {
                ungetc(c3, fp);
            } else if (c3 != EOF) {
                ungetc(c3, fp);
            }
        } else if (c2 != EOF) {
            ungetc(c2, fp);
        }

        emit_ansi_code(pipe_code_to_ansi(code));
        fflush(stdout);

        /*
         * Preserve a trailing ')' as literal text if it follows a code
         * like |08) in the art file.
         */
        int peek = fgetc(fp);
        if (peek != EOF) {
            if (peek == ')') {
                putchar(peek);
                fflush(stdout);
            } else {
                ungetc(peek, fp);
            }
        }
    }

    fclose(fp);
}

int rdq3_menu_art_available(const char *name) {
    char path[512];

    if (!name || !*name) return 0;
    if (!cfg_ansi_enabled_local()) return 0;

    snprintf(path, sizeof(path), "art/%s.ans", name);
    return file_exists_local(path);
}

void rdq3_maybe_show_menu_art(const char *name) {
    if (rdq3_menu_art_available(name))
        rdq3_show_screen(name);
}

void rdq3_show_screen(const char *topic) {
    char path[512];

    if (!topic || !*topic) return;
    if (!cfg_ansi_enabled_local()) return;

    snprintf(path, sizeof(path), "art/%s.ans", topic);
    if (!file_exists_local(path)) return;

    show_ans_file(path);
}

void rdq3_show_splash(void) {
    if (rdq3_menu_art_available("intro")) {
        rdq3_show_screen("intro");
        pause_enter();
    } else if (rdq3_menu_art_available("rdq3")) {
        rdq3_show_screen("rdq3");
        pause_enter();
    }
}