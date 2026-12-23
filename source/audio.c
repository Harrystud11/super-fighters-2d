#include "audio.h"

static int musicTrack = -1;
static int musicId = -1;

void audioInit(void)
{
	soundEnable();
	soundSetMixerVolume(100);
}

static const signed char *trackData(int track)
{
	return track == MUS_TITLE ? music_title : music_battle;
}

static unsigned int trackLen(int track)
{
	return track == MUS_TITLE ? music_title_len : music_battle_len;
}

void musicPlay(int track)
{
	/* Only one music track may play at a time: stop the old one first. */
	if (track == musicTrack && musicId >= 0) return;
	musicStop();
	musicId = soundPlaySample(trackData(track), SoundFormat_8Bit, trackLen(track),
	                          11025, 62, 64, true, 0);
	musicTrack = (musicId >= 0) ? track : -1;
}

void musicStop(void)
{
	if (musicId >= 0) soundKill(musicId);
	musicId = -1;
	musicTrack = -1;
}

void sfxPlay(int id)
{
	if (id < 0 || id >= SFX_COUNT) return;
	soundPlaySample(sfx_table[id], SoundFormat_8Bit, sfx_table_len[id],
	                11025, 104, 64, false, 0);
}
