/* RDQ3 -- the HD art: every hero and foe, the places they fight in, the
 * effects, and the
 * pictures of the realm (src/art_data.c, made by tools/make_art.py; cozmo's
 * ANSI art is in embedded_art_data.c).  Drawn once, at 8 x 16 pixels to
 * a character cell; art.c unpacks it and scales it to the caller's cells, or
 * down to half blocks. */
#ifndef RDQ3_ART_H
#define RDQ3_ART_H

#include "art_ids.h"

typedef struct { short w, h, ax, ay; unsigned size; const unsigned char *z; } ArtFrame;   /* ax, ay: the spot between its feet */
typedef struct { const char *name, *tag; const unsigned char *pal; int frames; ArtFrame f[4]; } Art;
extern const Art g_art[ART_COUNT];

int  art_find(const char *name);              /* a foe by its name in the game, -1 if none */
int  art_picture(const char *name);           /* a picture of the realm: "tavern"; -1 if none */

/* HD: pictures live in SyncTERM's cache.  art_send() puts one there the first
 * time; coordinates are in art pixels (640 x 224 for the whole scene) */
int  art_send(int id);                        /* 1 it's there */
void art_background(int id);                  /* load a place */
void art_begin(void);                         /* a new picture: the place, whole */
void art_draw(int id, int frame, int x, int y, int flip, int cut);   /* its anchor at x, y; cut: rows left off the bottom */
void art_end(void);                           /* show it */

/* half blocks: the same scene as 80 x 28 pixels */
void art_small_begin(int place);
void art_small_draw(int id, int frame, int x, int y, int flip, int cut);
void art_small_end(int row);                  /* into the cell buffer, from this screen row */
void art_small_picture(int id);               /* a whole picture of the realm, 80 x 44 */
#endif
