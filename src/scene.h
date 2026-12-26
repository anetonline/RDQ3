/* RDQ3 -- a battle on screen: the place, the hero and the foe on rows 1-14,
 * their names and hit points on 15-16, what happened on 17-21, and the
 * choices on 22.  HD pictures in SyncTERM 2.0, half blocks in 24-bit or
 * 256 colors.  While one is up, everything the game says lands on rows
 * 17-21 (see ui.c), and the next pausekey() or cls() takes it down.  Callers
 * with 16 colors get the fight as text: scene_start() returns 0. */
#ifndef RDQ3_SCENE_H
#define RDQ3_SCENE_H

int  scene_start(const char *foe, int foe_art, int place, int flip);   /* flip: the foe is a hero */
void scene_end(void);
int  scene_on(void);
void scene_hp(unsigned you, unsigned you_max, unsigned foe, unsigned foe_max);
void scene_say(const char *s);              /* |NN codes; \n ends a line */
void scene_choices(const char *s);          /* row 22 */
void scene_idle(void);                      /* while waiting for a key: they breathe */

enum { ACT_BLADE, ACT_WARCRY, ACT_STAB, ACT_NOVA, ACT_BOMB, ACT_HEAL };
void scene_hero(int act, int crit, int killed);
void scene_arrow(void);                     /* the ranger's */
void scene_foe_falls(void);                 /* to something other than your own blow */
enum { GOT_HIT, GOT_DODGE, GOT_BLOCK };
void scene_foe(int style, int result, int breath, int killed);   /* HIT_* */
void scene_escape(int ok);

/* a picture of the realm ("tavern"), whole screen, with a line under it, until
 * a key: 0 if this caller gets no pictures */
int  scene_picture(const char *name, const char *caption);

/* the lists: two riders, and points in place of hit points */
int  scene_tilt(const char *knight);
void scene_tilt_pass(int you_hit, int they_hit, int you_fall, int they_fall);   /* hit: -1 a shield, else 0 high, 1 middle, 2 low */
#endif
