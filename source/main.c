#include <nds.h>
#include <stdio.h>
#include "game.h"

/* shared game state */
int frameCount;
int matchTimer, matchOver, winnerIdx, shake;
int kos[2], dmgDealt[2];
int paused, pauseSel;
int selChar, cpuChar, selStage, selDiff, selStocks;
int gameState;

/* touch input */
int tDir, tEdgeA, tEdgeB, tEdgeJump, tEdgeX, tHeldX;
int tHeldA, tHeldB, tHeldJump;

/* ------------------------------------------------------------- utilities --- */

int rnd(void)
{
	static u32 s = 0x9E3779B9u;
	s ^= s << 13;
	s ^= s >> 17;
	s ^= s << 5;
	return (int)(s & 0x7FFF);
}

int irnd(int n)
{
	if (n <= 1) return 0;
	return rnd() % n;
}

int clamp(int v, int lo, int hi)
{
	return v < lo ? lo : (v > hi ? hi : v);
}

int iabs(int v)
{
	return v < 0 ? -v : v;
}

int sign(int v)
{
	return v < 0 ? -1 : 1;
}

/* --------------------------------------------------------------- touch ----- */

static void scan_touch(void)
{
	static int prevA, prevB, prevJ, prevX;
	int hA = 0, hB = 0, hJ = 0, hX = 0, dir = 0;

	if (keysHeld() & KEY_TOUCH) {
		touchPosition tp;
		touchRead(&tp);
		int x = tp.px, y = tp.py;

		/* D-pad around (44, 124) */
		if (x >= 32 && x <= 56) {
			if (y >= 88 && y < 114) dir |= 4;
			else if (y > 134 && y <= 160) dir |= 8;
		}
		if (y >= 112 && y <= 136) {
			if (x >= 12 && x < 33) dir |= 1;
			else if (x > 55 && x <= 78) dir |= 2;
		}
		/* action buttons */
		int dx, dy;
		dx = x - 206; dy = y - 126;
		if (dx * dx + dy * dy <= 22 * 22) hA = 1;
		dx = x - 160; dy = y - 148;
		if (dx * dx + dy * dy <= 17 * 17) hB = 1;
		dx = x - 212; dy = y - 80;
		if (dx * dx + dy * dy <= 17 * 17) hJ = 1;
		dx = x - 162; dy = y - 96;
		if (dx * dx + dy * dy <= 16 * 16) hX = 1;
	}

	tDir = dir;
	tEdgeA = hA && !prevA;
	tEdgeB = hB && !prevB;
	tEdgeJump = hJ && !prevJ;
	tEdgeX = hX && !prevX;
	tHeldA = hA;
	tHeldB = hB;
	tHeldJump = hJ;
	tHeldX = hX;
	prevA = hA;
	prevB = hB;
	prevJ = hJ;
	prevX = hX;
}

/* ---------------------------------------------------------------- start ---- */

/* Sub-screen cache. Menu screens are painted once into a RAM buffer and copied
 * to VRAM with DMA, which is fast enough to stay ahead of the display scan.
 * The key says what the content depends on; when it changes, the buffer is
 * repainted. */
static u16 subBuf[SW * SH] __attribute__((aligned(4)));
static int subKey = -1;
static int matchSerial;

static void sub_cache_put(u16 *fbSub, int key, void (*draw)(u16 *fb))
{
	if (key != subKey) {
		draw(subBuf);
		subKey = key;
	}
	dmaCopyWords(3, subBuf, fbSub, SW * SH * 2);
}

/* The top screen is painted into a RAM buffer and then copied to the back
 * VRAM buffer with DMA. Painting RAM is not visible on screen, so the picture
 * never tears. gfxFlip() swaps the buffers in vblank. */
static u16 topBuf[SW * SH] __attribute__((aligned(4)));
/* The bottom screen is also painted in RAM first and copied with DMA. */
static u16 subFrameBuf[SW * SH] __attribute__((aligned(4)));

static void top_show(u16 *fbTop)
{
	dmaCopyWords(3, topBuf, fbTop, SW * SH * 2);
}

static void start_match(void)
{
	matchSerial++;
	match_init();
	musicPlay(MUS_BATTLE);
	sfxPlay(SFX_START);
	gameState = GS_MATCH;
}

int main(void)
{
	gfxInit();
	audioInit();

	selChar = 0;
	cpuChar = 1;
	selStage = 0;
	selDiff = 3;
	selStocks = 3;
	gameState = GS_TITLE;
	musicPlay(MUS_TITLE);

	while (1) {
		scanKeys();
		u32 down = keysDown();
		scan_touch();
		frameCount++;

		switch (gameState) {
		case GS_TITLE:
			if (down & (KEY_START | KEY_A)) {
				sfxPlay(SFX_START);
				selChar = 0;
				gameState = GS_CHARSEL;
			}
			break;

		case GS_CHARSEL:
			if (down & KEY_LEFT) {
				selChar = (selChar + NUM_CHARS - 1) % NUM_CHARS;
				sfxPlay(SFX_MENU_MOVE);
			}
			if (down & KEY_RIGHT) {
				selChar = (selChar + 1) % NUM_CHARS;
				sfxPlay(SFX_MENU_MOVE);
			}
			if (down & KEY_A) {
				cpuChar = (selChar + 1 + irnd(NUM_CHARS - 1)) % NUM_CHARS;
				selStage = 0;
				sfxPlay(SFX_MENU_SELECT);
				gameState = GS_STAGESEL;
			}
			if (down & KEY_B) {
				sfxPlay(SFX_MENU_BACK);
				gameState = GS_TITLE;
			}
			break;

		case GS_STAGESEL:
			if (down & KEY_LEFT) {
				selStage = (selStage + NUM_STAGES - 1) % NUM_STAGES;
				sfxPlay(SFX_MENU_MOVE);
			}
			if (down & KEY_RIGHT) {
				selStage = (selStage + 1) % NUM_STAGES;
				sfxPlay(SFX_MENU_MOVE);
			}
			if (down & KEY_A) {
				sfxPlay(SFX_MENU_SELECT);
				gameState = GS_DIFF;
			}
			if (down & KEY_B) {
				sfxPlay(SFX_MENU_BACK);
				gameState = GS_CHARSEL;
			}
			break;

		case GS_DIFF:
			if (down & KEY_LEFT) {
				if (selDiff > 1) selDiff--;
				sfxPlay(SFX_MENU_MOVE);
			}
			if (down & KEY_RIGHT) {
				if (selDiff < 10) selDiff++;
				sfxPlay(SFX_MENU_MOVE);
			}
			if (down & KEY_UP) {
				if (selStocks < 5) selStocks++;
				sfxPlay(SFX_MENU_MOVE);
			}
			if (down & KEY_DOWN) {
				if (selStocks > 1) selStocks--;
				sfxPlay(SFX_MENU_MOVE);
			}
			if (down & KEY_A) start_match();
			if (down & KEY_B) {
				sfxPlay(SFX_MENU_BACK);
				gameState = GS_STAGESEL;
			}
			break;

		case GS_MATCH:
			if (down & KEY_START) {
				paused = !paused;
				pauseSel = 0;
				sfxPlay(SFX_PAUSE);
				break;
			}
			if (paused) {
				if (down & KEY_UP) {
					pauseSel = (pauseSel + 2) % 3;
					sfxPlay(SFX_MENU_MOVE);
				}
				if (down & KEY_DOWN) {
					pauseSel = (pauseSel + 1) % 3;
					sfxPlay(SFX_MENU_MOVE);
				}
				if (down & KEY_A) {
					sfxPlay(SFX_MENU_SELECT);
					if (pauseSel == 0) paused = 0;
					else if (pauseSel == 1) { matchSerial++; match_init(); paused = 0; sfxPlay(SFX_START); }
					else { paused = 0; gameState = GS_TITLE; musicPlay(MUS_TITLE); }
				}
				if (down & KEY_B) {
					paused = 0;
					sfxPlay(SFX_MENU_BACK);
				}
			} else {
				match_update();
				if (gameState == GS_RESULTS) musicPlay(MUS_TITLE);
			}
			break;

		case GS_RESULTS:
			if (down & KEY_A) {
				start_match();
			}
			if (down & KEY_X) {
				sfxPlay(SFX_MENU_SELECT);
				gameState = GS_CHARSEL;
			}
			if (down & KEY_B) {
				sfxPlay(SFX_MENU_BACK);
				gameState = GS_TITLE;
			}
			break;
		}

		/* Menu screens paint into RAM buffers and copy them with DMA. gfxFlip()
		 * waits for vblank and swaps the top screen buffers. */
		switch (gameState) {
		case GS_TITLE:
			sub_cache_put(fbSub, (frameCount >> 5) & 1, draw_title_sub);
			draw_title_top(topBuf, frameCount);
			top_show(fbTop);
			break;
		case GS_CHARSEL:
			sub_cache_put(fbSub, 100 + selChar, draw_charselect_sub);
			draw_charselect_top(topBuf, frameCount);
			top_show(fbTop);
			break;
		case GS_STAGESEL:
			sub_cache_put(fbSub, 200 + selStage, draw_stageselect_sub);
			draw_stageselect_top(topBuf, frameCount);
			top_show(fbTop);
			break;
		case GS_DIFF:
			sub_cache_put(fbSub, 300 + selDiff * 8 + selStocks, draw_diff_sub);
			draw_diff_top(topBuf, frameCount);
			top_show(fbTop);
			break;
		case GS_MATCH:
			if (paused) {
				sub_cache_put(fbSub, 400, draw_pause_sub);
				draw_pause_top(topBuf);
				top_show(fbTop);
			} else {
				draw_match_sub(subFrameBuf, frameCount);
				dmaCopyWords(3, subFrameBuf, fbSub, SW * SH * 2);
				draw_match_top(topBuf);
				top_show(fbTop);
			}
			break;
		case GS_RESULTS:
			sub_cache_put(fbSub, 10000 + matchSerial, draw_results_sub);
			draw_results_top(topBuf, frameCount);
			top_show(fbTop);
			break;
		}

		gfxFlip();
	}
	return 0;
}
