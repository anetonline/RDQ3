#include "../include/rdq3.h"

#define TURN_FILE DATA_DIR "/turns.dat"
#define LOCK_FILE DATA_DIR "/rdq3.lock"

typedef struct {
    char name[PLAYER_NAME_LEN];
    uint32_t day;
    uint32_t turns_left;
} TurnRecord;

static int with_lock(void) {
    FILE *fp = fopen(LOCK_FILE, "rb");
    if (fp) {
        fclose(fp);
        return 0;
    }
    fp = fopen(LOCK_FILE, "wb");
    if (!fp) return 0;
    fputs("lock\n", fp);
    fclose(fp);
    return 1;
}

static void release_lock(void) {
    remove(LOCK_FILE);
}

static int load_turns(TurnRecord *buf, int max) {
    FILE *fp = fopen(TURN_FILE, "rb");
    if (!fp) return 0;
    int n = 0;
    while (n < max && fread(&buf[n], sizeof(TurnRecord), 1, fp) == 1) n++;
    fclose(fp);
    return n;
}

static void save_turns(TurnRecord *buf, int n) {
    FILE *fp = fopen(TURN_FILE, "wb");
    if (!fp) return;
    fwrite(buf, sizeof(TurnRecord), (size_t)n, fp);
    fclose(fp);
}

uint32_t rdq3_turns_left(Player *p) {
    TurnRecord recs[512];
    uint32_t day = current_day_number();
    int n = load_turns(recs, 512);

    for (int i = 0; i < n; ++i) {
        if (strcasecmp(recs[i].name, p->name) == 0) {
            if (recs[i].day != day) {
                recs[i].day = day;
                recs[i].turns_left = (uint32_t)rdq3_cfg_daily_turns();
                save_turns(recs, n);
            }
            return recs[i].turns_left;
        }
    }

    if (n < 512) {
        memset(&recs[n], 0, sizeof(TurnRecord));
        snprintf(recs[n].name, sizeof(recs[n].name), "%s", p->name);
        recs[n].day = day;
        recs[n].turns_left = (uint32_t)rdq3_cfg_daily_turns();
        n++;
        save_turns(recs, n);
        return (uint32_t)rdq3_cfg_daily_turns();
    }

    return 0;
}

int rdq3_use_turn(Player *p) {
    TurnRecord recs[512];
    uint32_t day = current_day_number();
    int n = load_turns(recs, 512);

    for (int i = 0; i < n; ++i) {
        if (strcasecmp(recs[i].name, p->name) == 0) {
            if (recs[i].day != day) {
                recs[i].day = day;
                recs[i].turns_left = (uint32_t)rdq3_cfg_daily_turns();
            }
            if (recs[i].turns_left == 0) {
                save_turns(recs, n);
                return 0;
            }
            recs[i].turns_left--;
            save_turns(recs, n);
            return 1;
        }
    }

    if (n < 512) {
        memset(&recs[n], 0, sizeof(TurnRecord));
        snprintf(recs[n].name, sizeof(recs[n].name), "%s", p->name);
        recs[n].day = day;
        recs[n].turns_left = (uint32_t)(rdq3_cfg_daily_turns() - 1);
        n++;
        save_turns(recs, n);
        return 1;
    }

    return 0;
}

void rdq3_show_turns(Door32 *door, Player *p) {
    doutf(door, "Daily turns left: %u\n", rdq3_turns_left(p));
}

int rdq3_acquire_runtime_lock(Door32 *door) {
    (void)door;
    return 1;
}

void rdq3_release_runtime_lock(void) {
}
