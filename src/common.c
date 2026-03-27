#include "../include/rdq3.h"

void rng_seed(void) {
    srand((unsigned int)(time(NULL) ^ (uintptr_t)&rng_seed));
}

int roll(int min, int max) {
    if (max <= min) return min;
    return min + rand() % (max - min + 1);
}

void strlower(char *s) {
    for (; *s; ++s) *s = (char)tolower((unsigned char)*s);
}

void trim_newline(char *s) {
    size_t n = strlen(s);
    while (n && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = 0;
        --n;
    }
}

void pause_enter(void) {
    printf("\nPress ENTER to continue...");
    fflush(stdout);
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

int ask_int(const char *prompt, int min, int max) {
    char buf[64];
    int v;
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (!fgets(buf, sizeof(buf), stdin)) return min;
        v = atoi(buf);
        if (v >= min && v <= max) return v;
        printf("Enter a number from %d to %d.\n", min, max);
    }
}

void ask_string(const char *prompt, char *out, size_t outsz) {
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(out, (int)outsz, stdin)) {
        out[0] = 0;
        return;
    }
    trim_newline(out);
}

void ensure_dirs(void) {
    mkdir_p(DATA_DIR);
    mkdir_p(IBBS_DIR);
    mkdir_p(ANSI_DIR);
}

void clear_screen(void) {
    printf("\033[2J\033[H");
}

void color(int code) {
    printf("\033[%dm", code);
}

void reset_color(void) {
    printf("\033[0m");
}

void show_ansi_file(const char *path, int delay_ms) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return;

    int ch;
    while ((ch = fgetc(fp)) != EOF) {
        putchar(ch);
        fflush(stdout);
#ifdef _WIN32
        if (delay_ms > 0) Sleep((DWORD)delay_ms);
#else
        if (delay_ms > 0) usleep((unsigned int)delay_ms * 1000U);
#endif
    }

    fclose(fp);
}

uint32_t current_day_number(void) {
    return (uint32_t)(time(NULL) / 86400);
}

static void vout(Door32 *d, const char *fmt, va_list ap) {
    char buf[2048];
    vsnprintf(buf, sizeof(buf), fmt, ap);
    if (d && d->out) {
        fputs(buf, d->out);
        fflush(d->out);
    } else {
        fputs(buf, stdout);
        fflush(stdout);
    }
}

void dout(Door32 *d, const char *s) {
    if (d && d->out) {
        fputs(s, d->out);
        fflush(d->out);
    } else {
        fputs(s, stdout);
        fflush(stdout);
    }
}

void doutf(Door32 *d, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vout(d, fmt, ap);
    va_end(ap);
}

void dinput(Door32 *d, char *buf, size_t bufsz) {
    rdq3_readline(d, buf, bufsz);
}

int dyesno(Door32 *d, const char *prompt) {
    char buf[16];
    doutf(d, "%s [Y/N]: ", prompt);
    dinput(d, buf, sizeof(buf));
    return buf[0] == 'Y' || buf[0] == 'y';
}