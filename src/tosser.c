#include "../include/rdq3.h"

#define PKT_TOSS_LOG IBBS_DIR "/toss_log.txt"
#define PKT_TOSS_MANIFEST IBBS_DIR "/bundle_manifest.txt"

void toss_log(const char *fmt, ...) {
    FILE *fp = fopen(PKT_TOSS_LOG, "a");
    va_list ap;
    if (!fp) return;
    va_start(ap, fmt);
    vfprintf(fp, fmt, ap);
    fprintf(fp, "\n");
    va_end(ap);
    fclose(fp);
}

void rdq3_record_bundle_manifest(const char *bundle_name, const char *target_bbs, int packet_count) {
    FILE *fp = fopen(PKT_TOSS_MANIFEST, "a");
    if (!fp) return;
    fprintf(fp, "%s|%s|%d\n",
            bundle_name ? bundle_name : "unknown",
            target_bbs && *target_bbs ? target_bbs : "BROADCAST",
            packet_count);
    fclose(fp);
}

void rdq3_show_toss_log(Door32 *door) {
    FILE *fp = fopen(PKT_TOSS_LOG, "r");
    char line[256];
    if (!fp) {
        dout(door, "No toss log yet.\n");
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp))
        dout(door, line);
    fclose(fp);
    pause_enter();
}

void rdq3_show_bundle_manifest(Door32 *door) {
    FILE *fp = fopen(PKT_TOSS_MANIFEST, "r");
    char line[256];
    if (!fp) {
        dout(door, "No bundle manifest yet.\n");
        pause_enter();
        return;
    }
    while (fgets(line, sizeof(line), fp))
        dout(door, line);
    fclose(fp);
    pause_enter();
}
