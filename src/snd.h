/* RDQ3 -- sound effects and music.  Only for a terminal that says it can:
 *
 *   SyncTERM, cache working, audio APCs   sound files (tools/make_sounds.py),
 *   (SyncTERM 1.10 and later)             or tones if it can't decode files
 *   SyncTERM 2.0 with MIDI                + music
 *   any other SyncTERM                    "ANSI music": a few short tunes
 *
 * Every other terminal is sent none of it.  SyncTERM reference: docs/cterm.adoc
 * (Audio APCs, "ANSI" Music). */
#ifndef RDQ3_SND_H
#define RDQ3_SND_H

#include "sound_ids.h"            /* SFX_* */

enum { MUS_NONE, MUS_TITLE, MUS_TOWN, MUS_TAVERN, MUS_FOREST, MUS_DUNGEON, MUS_BATTLE, MUS_DRAGON, MUS_COUNT };

typedef struct { int sound, music; } SndPrefs;
extern SndPrefs g_snd;           /* the player's settings */

void snd_start(void);            /* after caps_detect(): load the patches */
void snd_stop(void);             /* fade out, put the terminal back */
void snd_apply(void);            /* after a setting changed */
int  snd_kind(void);             /* 0 none, 1 ANSI music beeps, 2 tones, 3 sound files */
int  snd_music_ok(void);         /* the terminal can play the music */
void snd_sfx(int id);
void snd_need(int id);           /* have it ready: it's about to be played */
void snd_jingle(int win);        /* a short tune: win / lose */
void snd_music(int track);       /* MUS_*; MUS_NONE stops; the same track keeps playing */
void snd_poll(void);             /* between frames: loops the music */
const char *snd_describe(void);  /* for the options screen */

#endif
