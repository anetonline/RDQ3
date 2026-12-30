/* RDQ3 -- starting the OpenDoors session (drop files, local mode) and
 * deciding who the caller is.  Same start-up fixes as ANetCHESS 2.3:
 *  - DOOR32.SYS with Comm Type 2 / Handle -1 (a "use stdio" sentinel some
 *    BBSes write) is rewritten to 0/0, or OpenDoors treats -1 as a socket.
 *  - On Windows a comm-type-0 (local) drop file also gets its baud zeroed,
 *    or OpenDoors tries to open a serial port and quits.
 *  - OpenDoors keeps 59 characters of the drop file's path: a DOOR32.SYS with
 *    a longer one is read through a copy with a short name.
 *  - Carrier detection and the inactivity timeout stay ON, so a caller who
 *    hangs up never leaves the door holding the node. */
#include "../include/rdq3.h"
#include "OpenDoor.h"
#include <dirent.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif

Door32 g_door;
static char g_fixed_dropfile[1024];

static int all_digits(const char *s, size_t n)
{
    size_t i;
    if (!n) return 0;
    for (i = 0; i < n; i++) if (s[i] < '0' || s[i] > '9') return 0;
    return 1;
}

/* od<pid>door32.sys copies left by a session that died hard */
static void sweep_stale(const char *dir, const char *suffix)
{
    DIR *d = opendir(dir);
    struct dirent *e;
    size_t sl = strlen(suffix);
    time_t now = time(NULL);
    if (!d) return;
    while ((e = readdir(d)) != NULL) {
        const char *n = e->d_name;
        size_t len = strlen(n);
        char full[1280];
        struct stat st;
        if (len <= 2 + sl || n[0] != 'o' || n[1] != 'd' || strcmp(n + len - sl, suffix) || !all_digits(n + 2, len - 2 - sl)) continue;
        snprintf(full, sizeof full, "%s/%s", dir, n);
        if (stat(full, &st) == 0 && now - st.st_mtime > 300) remove(full);
    }
    closedir(d);
}

/* a caller on a socket whose speed is 0: OpenDoors would take that for a local
 * session, and the caller would see nothing */
static int no_speed(const char *l1, const char *l2, const char *l3)
{
    return atoi(l1) == 2 && atoi(l2) > 0 && atoi(l3) == 0;
}

static int needs_fixing(const char *path)
{
    FILE *f;
    char l1[64], l2[64], l3[64];
    size_t n = strlen(path);
    int ok;
    /* DOOR32.SYS only: a DOOR.SYS starts "COM0:", which reads as 0, and must
     * never be rewritten (it would become a broken DOOR32.SYS) */
    if (n < 10 || strcasecmp(path + n - 10, "door32.sys")) return 0;
    f = fopen(path, "r");
    if (!f) return 0;
    ok = fgets(l1, sizeof l1, f) && fgets(l2, sizeof l2, f);
    if (!ok || !fgets(l3, sizeof l3, f)) l3[0] = 0;
    fclose(f);
    if (!ok) return 0;
    if (no_speed(l1, l2, l3)) return 1;
    if (n >= sizeof od_control.info_path) return 1;
    if (atoi(l2) < 0) return 1;
#ifdef _WIN32
    if (atoi(l1) == 0) return 1;
#endif
    return 0;
}

static int write_fixed(const char *src)
{
    FILE *in = fopen(src, "r"), *out;
    char line[256], l1[64] = "", l2[64] = "", l3[64] = "";
    int n = 0, local, slow;
    if (!in) return 0;
    if (!fgets(l1, sizeof l1, in) || !fgets(l2, sizeof l2, in)) { fclose(in); return 0; }
    if (!fgets(l3, sizeof l3, in)) l3[0] = 0;
    slow = no_speed(l1, l2, l3);
    local = atoi(l2) < 0;                             /* a real handle is never touched */
#ifdef _WIN32
    if (atoi(l1) == 0) local = 1;
#endif
    rewind(in);
#ifdef _WIN32
    snprintf(g_fixed_dropfile, sizeof g_fixed_dropfile, "od%ddoor32.sys", (int)getpid());
#else
    snprintf(g_fixed_dropfile, sizeof g_fixed_dropfile, "/tmp/od%ddoor32.sys", (int)getpid());
#endif
    out = fopen(g_fixed_dropfile, "w");
    if (!out) { fclose(in); g_fixed_dropfile[0] = 0; return 0; }
    while (fgets(line, sizeof line, in)) {
        n++;
        if (slow && n == 3) fputs("38400\n", out);
        else if (!local) fputs(line, out);
        else if (n == 1 || n == 2) fputs("0\n", out);
#ifdef _WIN32
        else if (n == 3) fputs("0\n", out);
#endif
        else fputs(line, out);
    }
    fclose(in);
    fclose(out);
    return 1;
}

int door32_init(Door32 *d, int argc, char **argv)
{
    int i, j;
    char local_user[USER_LEN] = "", local_bbs[64] = "";
    memset(d, 0, sizeof *d);

#ifdef _WIN32
    sweep_stale(".", "door32.sys");
#else
    sweep_stale("/tmp", "door32.sys");
#endif

    /* our own local-test options; OpenDoors would reject them */
    for (i = j = 1; i < argc; i++) {
        if ((!strcmp(argv[i], "--user") || !strcmp(argv[i], "-u")) && i + 1 < argc) { snprintf(local_user, sizeof local_user, "%s", argv[++i]); continue; }
        if ((!strcmp(argv[i], "--bbs") || !strcmp(argv[i], "-b")) && i + 1 < argc) { snprintf(local_bbs, sizeof local_bbs, "%s", argv[++i]); continue; }
        argv[j++] = argv[i];
    }
    argc = j;
    argv[argc] = NULL;

    for (i = 1; i < argc - 1; i++)
        if (!strcasecmp(argv[i], "-D") || !strcasecmp(argv[i], "-DROPFILE")) {
            if (needs_fixing(argv[i + 1]) && write_fixed(argv[i + 1])) argv[i + 1] = g_fixed_dropfile;
            break;
        }

    od_parse_cmd_line(argc, argv);
    od_control.od_disable = DIS_NAME_PROMPT | DIS_BPS_SETTING;
    od_init();
    if (g_fixed_dropfile[0]) remove(g_fixed_dropfile);
    od_control.od_page_pausing = FALSE;

    d->local = od_control.od_info_type == NO_DOOR_FILE;
    d->node = od_control.od_node > 0 ? (int)od_control.od_node : 1;
    d->sec_level = (int)od_control.user_security;
    if (local_user[0]) snprintf(d->user_name, sizeof d->user_name, "%s", local_user);
    else if (od_control.user_name[0]) snprintf(d->user_name, sizeof d->user_name, "%s", od_control.user_name);
    else snprintf(d->user_name, sizeof d->user_name, "%s", "Sysop");
    snprintf(d->bbs_name, sizeof d->bbs_name, "%s", local_bbs[0] ? local_bbs : rdq3_cfg_bbs_name());

    /* Admin comes from the BBS account, never from a character name:
     * the BBS user name listed as admin_name=, or a security level at or
     * above admin_min_security= (0 = off).  The sysop at the local
     * console (no drop file) is always admin. */
    {
        int min_sec = cfg_int("admin_min_security", 0);
        d->is_admin = od_control.od_info_type == NO_DOOR_FILE
                   || cfg_has_value("admin_name", d->user_name)
                   || (min_sec > 0 && d->sec_level >= min_sec);
    }
    return 1;
}
