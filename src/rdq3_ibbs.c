#include "../include/rdq3.h"
#include "../include/rdq3_ibbs.h"
#include "../include/rdq3_ibbs_cfg.h"
#include <dirent.h>

static void mkpath_ibbs(const char *path) {
    char tmp[512];
    char *p;
    if (!path || !*path) return;
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (p = tmp + 1; *p; ++p) {
        if (*p == '/' || *p == '\\') {
            char c = *p;
            *p = 0;
            mkdir_p(tmp);
            *p = c;
        }
    }
    mkdir_p(tmp);
}

static void usage(void) {
    puts("RDQ3-IBBS commands:");
    puts("  rdq3-ibbs setup");
    puts("  rdq3-ibbs out");
    puts("  rdq3-ibbs in");
    puts("  rdq3-ibbs maint");
    puts("  rdq3-ibbs scores");
    puts("  rdq3-ibbs export-scores");
    puts("  rdq3-ibbs relay-scores");
    puts("  rdq3-ibbs rebroadcast");
    puts("  rdq3-ibbs list");
    puts("  rdq3-ibbs manifest");
    puts("  rdq3-ibbs tosslog");
    puts("  rdq3-ibbs forwardlog");
}

static int cmd_setup(void) {
    RDQ3IBBSCfg cfg;
    rdq3_ibbs_default_cfg(&cfg);
    mkpath_ibbs(cfg.in_dir);
    mkpath_ibbs(cfg.out_dir);
    mkpath_ibbs(cfg.archive_dir);
    mkpath_ibbs(cfg.bad_dir);
    mkdir_p("cfg");
    if (!rdq3_ibbs_save_cfg("cfg/rdq3-ibbs.cfg", &cfg)) {
        fputs("Could not write cfg/rdq3-ibbs.cfg\n", stderr);
        return 1;
    }
    puts("Wrote cfg/rdq3-ibbs.cfg");
    return 0;
}

static int cmd_out(void) {
    RDQ3IBBSCfg cfg;
    char cmd[1024];
    int built;
    int forwarded;
    rdq3_ibbs_load_cfg("cfg/rdq3-ibbs.cfg", &cfg);
    mkpath_ibbs(cfg.out_dir);
    forwarded = rdq3_ibbs_forward_pending();
    rdq3_ibbs_rebroadcast_hub_data();
    built = rdq3_ibbs_build_from_queue(cfg.routing_file, cfg.out_dir);
    rdq3_ibbs_build_native_bundles(cfg.out_dir);
    int rc = system(cmd);
    if (rc != 0) fprintf(stderr, "Pack step failed.\n");
    printf("Forwarded %d packet file(s).\n", forwarded);
    printf("Built %d packet file(s).\n", built);
    return 0;
}

static int cmd_in(void) {
    RDQ3IBBSCfg cfg;
    DIR *dir;
    struct dirent *de;
    char path[768];
    char arch[768];

    rdq3_ibbs_load_cfg("cfg/rdq3-ibbs.cfg", &cfg);
    mkpath_ibbs(cfg.in_dir);
    mkpath_ibbs(cfg.archive_dir);
    mkpath_ibbs(cfg.bad_dir);

    dir = opendir(cfg.in_dir);
    if (!dir) {
        fputs("Could not open in_dir\n", stderr);
        return 1;
    }

    while ((de = readdir(dir)) != NULL) {
        if (de->d_name[0] == '.') continue;
        if (!strstr(de->d_name, ".zip") &&
            !strstr(de->d_name, ".2plus") &&
            !strstr(de->d_name, ".bndl")) continue;

        snprintf(path, sizeof(path), "%s/%s", cfg.in_dir, de->d_name);
        if (rdq3_ibbs_import_bundle(path)) {
            snprintf(arch, sizeof(arch), "%s/%s", cfg.archive_dir, de->d_name);
            rename(path, arch);
            printf("Imported %s\n", de->d_name);
        } else {
            snprintf(arch, sizeof(arch), "%s/%s", cfg.bad_dir, de->d_name);
            rename(path, arch);
            printf("Moved bad bundle %s\n", de->d_name);
        }
    }

    closedir(dir);
    return 0;
}

static int show_file(const char *path) {
    FILE *fp = fopen(path, "r");
    char line[512];
    if (!fp) {
        puts("No file yet.");
        return 0;
    }
    while (fgets(line, sizeof(line), fp)) fputs(line, stdout);
    fclose(fp);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        usage();
        return 1;
    }
    ensure_dirs();
    if (strcmp(argv[1], "setup") == 0) return cmd_setup();
    if (strcmp(argv[1], "out") == 0) return cmd_out();
    if (strcmp(argv[1], "in") == 0) return cmd_in();
    if (strcmp(argv[1], "maint") == 0) return system("python3 util/rdq3_ibbs_maint.py");
    if (strcmp(argv[1], "scores") == 0) return system("python3 util/rdq3_ibbs_scores_merge.py && python3 util/rdq3_ibbs_scores.py");
    if (strcmp(argv[1], "export-scores") == 0) { rdq3_ibbs_export_scores_to_relay(); return 0; }
    if (strcmp(argv[1], "relay-scores") == 0) return system("python3 util/rdq3_ibbs_emit_scores.py");
    if (strcmp(argv[1], "rebroadcast") == 0) { rdq3_ibbs_rebroadcast_hub_data(); return 0; }
    if (strcmp(argv[1], "list") == 0) return show_file(IBBS_DIR "/queue_meta.txt");
    if (strcmp(argv[1], "manifest") == 0) return show_file(IBBS_DIR "/bundle_manifest.txt");
    if (strcmp(argv[1], "tosslog") == 0) return show_file(IBBS_DIR "/toss_log.txt");
    if (strcmp(argv[1], "forwardlog") == 0) { rdq3_ibbs_show_forward_log(); return 0; }
    usage();
    return 1;
}
