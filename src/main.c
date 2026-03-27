#include "../include/rdq3.h"

#ifdef _WIN32
#include <windows.h>
static void enable_windows_ansi(void) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;
    DWORD mode = 0;
    if (!GetConsoleMode(hOut, &mode)) return;
    mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, mode);
}
#else
static void enable_windows_ansi(void) { }
#endif


int main(int argc, char **argv) {
    ensure_dirs();
    rng_seed();
    enable_windows_ansi();

    Door32 door;
    const char *drop = argc > 1 ? argv[1] : NULL;
    door32_init(&door, drop);
    rdq3_apply_local_identity(&door, argc, argv);
    if (!rdq3_acquire_runtime_lock(&door)) return 1;

    rdq3_show_splash();

    clear_screen();
    color(36);
    dout(&door, "========================================\n");
    dout(&door, "       REALMS OF DESPAIR RDQ3 DOOR      \n");
    dout(&door, "========================================\n");
    reset_color();

    Player p;
    if (!load_or_create_player(&p, door.user_name, door.bbs_name, (uint32_t)door.node)) {
        dout(&door, "Failed to load player database.\n");
        return 1;
    }
    rdq3_ibbs_autopack_login(&door, &p);
    rdq3_ibbs_queue_login_heartbeat(&p);
    if (p.level == 1 && strcmp(p.class_name, "Adventurer") == 0 && p.exp == 0 && p.wins == 0 && p.losses == 0) {
        char buf[16];
        dout(&door, "Choose your class:\n1) Warrior\n2) Rogue\n3) Mage\n> ");
        dinput(&door, buf, sizeof(buf));
        switch (atoi(buf)) {
            case 1:
                snprintf(p.class_name, sizeof(p.class_name), "Warrior");
                p.str += 3;
                p.max_hp += 10;
                p.hp = p.max_hp;
                break;
            case 2:
                snprintf(p.class_name, sizeof(p.class_name), "Rogue");
                p.agi += 4;
                break;
            default:
                snprintf(p.class_name, sizeof(p.class_name), "Mage");
                p.intel += 4;
                break;
        }
        rdq3_ibbs_queue_player_delta(&p);
        rdq3_ibbs_queue_world_delta(&p);
        rdq3_ibbs_autopack_logout(&p);
        save_player(&p);
    }

    rdq3_main_menu(&door, &p);
    dout(&door, "\nThanks for playing RDQ3.\n");
    rdq3_release_runtime_lock();
    door32_close(&door);
    return 0;
}
