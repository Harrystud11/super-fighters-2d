#ifndef AUDIO_H
#define AUDIO_H

#include <nds.h>

enum { MUS_TITLE = 0, MUS_BATTLE = 1, MUS_COUNT };

enum {
	SFX_MENU_MOVE = 0, SFX_MENU_SELECT, SFX_MENU_BACK, SFX_JUMP, SFX_DJUMP,
	SFX_HIT1, SFX_HIT2, SFX_HIT3, SFX_SHIELD, SFX_KO, SFX_SPECIAL, SFX_PROJ,
	SFX_LAND, SFX_START, SFX_PAUSE, SFX_BREAK, SFX_COUNT
};

extern const signed char music_title[];
extern const unsigned int music_title_len;
extern const signed char music_battle[];
extern const unsigned int music_battle_len;

extern const signed char *const sfx_table[SFX_COUNT];
extern const unsigned int sfx_table_len[SFX_COUNT];

void audioInit(void);
void musicPlay(int track);   /* starts a looping track if it is not playing already */
void musicStop(void);
void sfxPlay(int id);

#endif
