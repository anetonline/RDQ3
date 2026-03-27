#include "../include/rdq3.h"

#define CHAR_FILE DATA_DIR "/characters.dat"

typedef struct {
    char user_name[32];
    char char_name[32];
    char sex[8];
} CharRecord;

static int load_chars(CharRecord *buf, int max) {
    FILE *fp = fopen(CHAR_FILE, "rb");
    int n = 0;
    if (!fp) return 0;
    while (n < max && fread(&buf[n], sizeof(CharRecord), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_chars(CharRecord *buf, int n) {
    FILE *fp = fopen(CHAR_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(CharRecord), (size_t)n, fp);
    fclose(fp);
}

static int get_char_record(const char *user, CharRecord *out) {
    CharRecord recs[512];
    int n = load_chars(recs, 512);
    for (int i = 0; i < n; ++i) {
        if (strcasecmp(recs[i].user_name, user) == 0) {
            if (out) *out = recs[i];
            return 1;
        }
    }
    return 0;
}

static void put_char_record(const CharRecord *rec) {
    CharRecord recs[512];
    int n = load_chars(recs, 512);
    for (int i = 0; i < n; ++i) {
        if (strcasecmp(recs[i].user_name, rec->user_name) == 0) {
            recs[i] = *rec;
            save_chars(recs, n);
            return;
        }
    }
    if (n < 512) {
        recs[n++] = *rec;
        save_chars(recs, n);
    }
}

void rdq3_character_setup(Door32 *door, Player *p) {
    CharRecord rec;
    char buf[64];
    if (!door || !p) return;

    if (get_char_record(door->user_name, &rec)) {
        if (rec.char_name[0])
            snprintf(p->name, sizeof(p->name), "%s", rec.char_name);
        save_player(p);
        return;
    }

    memset(&rec, 0, sizeof(rec));
    snprintf(rec.user_name, sizeof(rec.user_name), "%s",
             door->user_name[0] ? door->user_name : "LocalUser");

    dout(door, "\nFirst-time character setup\n");
    ask_string("Character name: ", buf, sizeof(buf));
    if (!buf[0])
        snprintf(buf, sizeof(buf), "%s",
                 door->user_name[0] ? door->user_name : "Hero");
    strncpy(rec.char_name, buf, sizeof(rec.char_name) - 1);
    rec.char_name[sizeof(rec.char_name) - 1] = 0;

    for (;;) {
        dout(door, "Sex: 1) Male  2) Female\n> ");
        dinput(door, buf, sizeof(buf));
        if (atoi(buf) == 1) { snprintf(rec.sex, sizeof(rec.sex), "Male"); break; }
        if (atoi(buf) == 2) { snprintf(rec.sex, sizeof(rec.sex), "Female"); break; }
    }

    snprintf(p->name, sizeof(p->name), "%s", rec.char_name);
    put_char_record(&rec);
    save_player(p);
}
