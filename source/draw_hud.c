#include <stdio.h>
#include "game.h"

/* --------------------------------------------------------------- helpers --- */

static void textRight(u16 *fb, int xr, int y, const char *s, u16 c, int scale)
{
	textDraw(fb, xr - textWidth(s, scale), y, s, c, scale);
}

static void textCenterSh(u16 *fb, int y, const char *s, u16 c, int scale)
{
	textCenterShadow(fb, y, s, c, scale);
}

static u16 pctColor(int dmg)
{
	if (dmg < 35) return C(255, 255, 255);
	if (dmg < 70) return C(255, 244, 140);
	if (dmg < 110) return C(255, 190, 80);
	if (dmg < 160) return C(255, 110, 80);
	return C(255, 70, 90);
}

static void stock_dot(u16 *fb, int x, int y, u16 col)
{
	fbCircle(fb, x, y, 3, C(16, 12, 36));
	fbCircle(fb, x, y, 2, col);
	fbCircle(fb, x - 1, y - 1, 1, C(255, 255, 255));
}

static void tri_up(u16 *fb, int cx, int y, u16 c)
{
	for (int k = 0; k < 5; k++) fbRect(fb, cx - k, y + k, 2 * k + 1, 1, c);
}

static void tri_down(u16 *fb, int cx, int y, u16 c)
{
	for (int k = 0; k < 5; k++) fbRect(fb, cx - k, y + 4 - k, 2 * k + 1, 1, c);
}

static void tri_left(u16 *fb, int x, int cy, u16 c)
{
	for (int k = 0; k < 5; k++) fbRect(fb, x + k, cy - k, 1, 2 * k + 1, c);
}

static void tri_right(u16 *fb, int x, int cy, u16 c)
{
	for (int k = 0; k < 5; k++) fbRect(fb, x + 4 - k, cy - k, 1, 2 * k + 1, c);
}

/* ------------------------------------------------------------- match top --- */

static void draw_hud_player_top(u16 *fb, int i)
{
	Fighter *f = &fighters[i];
	const CharDef *d = &chars[f->cid];
	int left = (i == 0);

	if (left) {
		fbRect(fb, 0, 0, SW, 34, C(12, 10, 36));
		fbRect(fb, 0, 34, SW, 1, C(90, 84, 170));
	}
	drawPortrait(fb, f->cid, left ? 2 : SW - 34, 2);

	char buf[24];
	int nameW = textWidth(d->name, 1);
	int out = (f->state == ST_OUT);
	if (out) {
		sprintf(buf, "OUT");
	} else {
		sprintf(buf, "%d%%", f->damage);
	}
	u16 pcol = out ? C(200, 204, 230) : pctColor(f->damage);

	if (left) {
		textDrawShadow(fb, 38, 5, d->name, C(255, 255, 255), 1);
		textDrawShadow(fb, 38, 15, buf, pcol, out ? 1 : 2);
		for (int s = 0; s < f->stocks; s++) stock_dot(fb, 46 + nameW + s * 8, 9, d->cAccent);
	} else {
		textDrawShadow(fb, SW - 38 - nameW, 5, d->name, C(255, 255, 255), 1);
		if (f->isCPU) {
			sprintf(buf, "CPU %d", selDiff);
			int cw = textWidth(buf, 1);
			textDrawShadow(fb, SW - 38 - nameW - 6 - cw, 5, buf, C(255, 200, 120), 1);
		}
		if (out) sprintf(buf, "OUT");
		else sprintf(buf, "%d%%", f->damage);
		int pw = textWidth(buf, out ? 1 : 2);
		textDrawShadow(fb, SW - 38 - pw, 15, buf, pcol, out ? 1 : 2);
		for (int s = 0; s < f->stocks; s++) stock_dot(fb, SW - 46 - nameW - s * 8, 9, d->cAccent);
	}
}

void draw_match_top(u16 *fb)
{
	draw_stage_bg(fb, selStage, matchTimer);
	draw_stage_plats(fb, selStage, matchTimer);
	draw_fighters(fb);
	draw_projectiles(fb);
	draw_fx(fb);
	if (shake > 0) {
		int a = shake * 2;
		if (a > 22) a = 22;
		fbBlendRect(fb, 0, 0, SW, 3, C(255, 255, 255), a);
		fbBlendRect(fb, 0, SH - 3, SW, 3, C(255, 255, 255), a);
		fbBlendRect(fb, 0, 0, 3, SH, C(255, 255, 255), a);
		fbBlendRect(fb, SW - 3, 0, 3, SH, C(255, 255, 255), a);
	}
	for (int i = 0; i < 2; i++) draw_hud_player_top(fb, i);
}

/* ---------------------------------------------------------- match bottom --- */

static void draw_sub_player(u16 *fb, int i)
{
	Fighter *f = &fighters[i];
	const CharDef *d = &chars[f->cid];
	int left = (i == 0);
	int out = (f->state == ST_OUT);
	char buf[24];

	if (left) {
		drawPortrait(fb, f->cid, 2, 4);
		textDraw(fb, 38, 5, d->name, C(255, 255, 255), 1);
		int nameW = textWidth(d->name, 1);
		for (int s = 0; s < f->stocks; s++) stock_dot(fb, 44 + nameW + s * 8, 9, d->cAccent);
		if (out) sprintf(buf, "OUT");
		else sprintf(buf, "%d%%", f->damage);
		textDraw(fb, 38, 15, buf, out ? C(180, 184, 220) : pctColor(f->damage), 2);
		/* damage bar */
		fbRect(fb, 38, 31, 68, 4, C(34, 30, 70));
		int fill = f->damage * 68 / 200;
		if (fill > 68) fill = 68;
		if (!out) fbRect(fb, 38, 31, fill, 4, pctColor(f->damage));
		fbFrame(fb, 38, 31, 68, 4, C(90, 84, 160));
	} else {
		drawPortrait(fb, f->cid, SW - 34, 4);
		int nameW = textWidth(d->name, 1);
		textDraw(fb, SW - 38 - nameW, 5, d->name, C(255, 255, 255), 1);
		sprintf(buf, "LV %d", selDiff);
		int lw = textWidth(buf, 1);
		textDraw(fb, SW - 44 - nameW - lw, 5, buf, C(255, 200, 120), 1);
		for (int s = 0; s < f->stocks; s++) stock_dot(fb, SW - 44 - nameW - lw - 6 - s * 8, 9, d->cAccent);
		if (out) sprintf(buf, "OUT");
		else sprintf(buf, "%d%%", f->damage);
		int pw = textWidth(buf, 2);
		textDraw(fb, SW - 38 - pw, 15, buf, out ? C(180, 184, 220) : pctColor(f->damage), 2);
		fbRect(fb, 150, 31, 68, 4, C(34, 30, 70));
		int fill = f->damage * 68 / 200;
		if (fill > 68) fill = 68;
		if (!out) fbRect(fb, 218 - fill, 31, fill, 4, pctColor(f->damage));
		fbFrame(fb, 150, 31, 68, 4, C(90, 84, 160));
		fbFrame(fb, 150, 31, 68, 4, C(90, 84, 160));
	}
}

static void draw_button(u16 *fb, int cx, int cy, int r, const char *key, const char *label, u16 base, u16 hi, int pressed)
{
	fbCircle(fb, cx, cy + 2, r, C(8, 6, 26));
	fbCircle(fb, cx, cy, r, C(14, 12, 38));
	fbCircle(fb, cx, cy, r - 2, pressed ? hi : base);
	fbCircle(fb, cx - r / 3, cy - r / 3, r / 5, pressed ? C(255, 255, 255) : C(255, 236, 236));
	textDraw(fb, cx - textWidth(key, 2) / 2, cy - 7, key, C(255, 255, 255), 2);
	if (label) textDraw(fb, cx - textWidth(label, 1) / 2, cy + r + 3, label, C(170, 180, 230), 1);
}

void draw_match_sub(u16 *fb, int tick)
{
	fbFillDma(fb, C(16, 14, 44));
	fbRect(fb, 0, 0, SW, 42, C(24, 20, 62));
	fbRect(fb, 0, 42, SW, 1, C(90, 84, 170));
	for (int i = 0; i < 2; i++) draw_sub_player(fb, i);

	/* centre column: timer and level */
	int secs = matchTimer / 60;
	char buf[16];
	sprintf(buf, "%d:%02d", secs / 60, secs % 60);
	textCenter(fb, 5, buf, C(255, 236, 120), 1);
	sprintf(buf, "LV%d", selDiff);
	textCenter(fb, 17, buf, C(255, 180, 120), 1);
	textCenterShadow(fb, 29, "VS", C(255, 222, 64), 1);

	/* touch control label */
	textCenter(fb, 46, "TOUCH CONTROLS", C(120, 130, 190), 1);

	/* ---- D-pad ---- */
	int dx = 44, dy = 124;
	u16 padC = C(50, 46, 100), padE = C(110, 104, 190), padHi = C(90, 180, 255);
	fbRect(fb, 33, 98, 22, 26, (tDir & 4) ? padHi : padC);
	fbRect(fb, 33, 124, 22, 26, (tDir & 8) ? padHi : padC);
	fbRect(fb, 18, 113, 26, 22, (tDir & 1) ? padHi : padC);
	fbRect(fb, 44, 113, 26, 22, (tDir & 2) ? padHi : padC);
	fbRect(fb, 33, 113, 22, 22, C(34, 30, 74));
	fbFrame(fb, 33, 98, 22, 26, padE);
	fbFrame(fb, 33, 124, 22, 26, padE);
	fbFrame(fb, 18, 113, 26, 22, padE);
	fbFrame(fb, 44, 113, 26, 22, padE);
	fbFrame(fb, 33, 113, 22, 22, padE);
	tri_up(fb, dx, 102, (tDir & 4) ? C(255, 255, 255) : C(200, 204, 240));
	tri_down(fb, dx, 143, (tDir & 8) ? C(255, 255, 255) : C(200, 204, 240));
	tri_left(fb, 21, dy, (tDir & 1) ? C(255, 255, 255) : C(200, 204, 240));
	tri_right(fb, 64, dy, (tDir & 2) ? C(255, 255, 255) : C(200, 204, 240));
	fbRect(fb, dx - 3, dy - 3, 6, 6, C(90, 84, 170));

	/* ---- action buttons ---- */
	draw_button(fb, 212, 80, 15, "L", "JUMP", C(56, 176, 108), C(120, 240, 170), tHeldJump);
	draw_button(fb, 162, 96, 14, "X", "DODGE", C(214, 176, 48), C(255, 232, 120), tHeldX);
	draw_button(fb, 206, 126, 18, "A", "ATTACK", C(210, 58, 70), C(255, 130, 140), tHeldA);
	draw_button(fb, 160, 148, 14, "B", "SPECIAL", C(58, 106, 220), C(130, 180, 255), tHeldB);

	textDraw(fb, 6, 180, "OR USE THE DS BUTTONS", C(100, 108, 160), 1);
	if ((tick >> 4) & 1) textDraw(fb, 212, 60, "TOUCH", C(150, 160, 220), 1);
}

/* ---------------------------------------------------------------- pause ---- */

void draw_pause_top(u16 *fb)
{
	draw_match_top(fb);
	fbRect(fb, 58, 50, 148, 102, C(4, 4, 14));
	fbRect(fb, 50, 54, 8, 102, C(4, 4, 14));
	fbRect(fb, 54, 46, 148, 102, C(20, 18, 62));
	fbFrame(fb, 54, 46, 148, 102, C(255, 222, 64));
	fbFrame(fb, 56, 48, 144, 98, C(90, 84, 170));
	textCenterShadow(fb, 56, "PAUSED", C(255, 222, 64), 2);
	static const char *items[3] = { "RESUME", "RESTART MATCH", "QUIT TO TITLE" };
	for (int i = 0; i < 3; i++) {
		int y = 88 + i * 17;
		int sel = (i == pauseSel);
		u16 c = sel ? C(255, 236, 120) : C(220, 224, 250);
		int x = (SW - textWidth(items[i], 1)) / 2;
		textDraw(fb, x, y, items[i], c, 1);
		if (sel) textDraw(fb, x - 12, y, ">", C(255, 236, 120), 1);
	}
	textCenter(fb, 156, "UP/DOWN: CHOOSE  A: OK  START: RESUME", C(200, 204, 240), 1);
}

void draw_pause_sub(u16 *fb)
{
	fbGradRect(fb, 0, 0, SW, SH, C(10, 10, 36), C(34, 20, 66));
	fbRect(fb, 4, 4, 248, 184, C(16, 14, 48));
	fbFrame(fb, 4, 4, 248, 184, C(90, 84, 160));
	textCenterShadow(fb, 9, "CONTROLS", C(255, 222, 64), 2);

	static const char *rows[9][2] = {
		{"D-PAD", "MOVE. HOLD DIRECTION + A = ATTACK"},
		{"A", "ATTACK  UP+A: UP  SIDE+A: STRONG"},
		{"B", "CHARACTER SPECIAL"},
		{"L / R", "JUMP. AGAIN IN AIR: DOUBLE JUMP"},
		{"X", "SHIELD. X+LEFT/RIGHT: DODGE ROLL"},
		{"DOWN", "DOWN+L/R ON FLOATING PLAT: DROP"},
		{"START", "PAUSE / RESUME"},
		{"TIP", "TIP: DAMAGE % UP = FLIES FARTHER"},
		{"WIN", "KO: KNOCK RIVAL PAST SCREEN EDGE"},
	};
	for (int i = 0; i < 9; i++) {
		int y = 34 + i * 15;
		textDraw(fb, 14, y, rows[i][0], C(255, 236, 120), 1);
		textDraw(fb, 54, y, rows[i][1], C(232, 236, 252), 1);
		fbRect(fb, 10, y + 11, 236, 1, C(40, 36, 84));
	}
}

/* -------------------------------------------------------------- results ---- */

void draw_results_top(u16 *fb, int tick)
{
	fbGradRect(fb, 0, 0, SW, SH, C(16, 12, 50), C(74, 30, 112));
	for (int i = 0; i < 40; i++) {
		unsigned h = (unsigned)(i * 2654435761u + 12345u) >> 8;
		int x = h % SW, y = (h >> 9) % (SH - 40);
		int tw = (tick + i * 17) & 63;
		u16 c = tw < 12 ? C(255, 255, 255) : (tw < 32 ? C(150, 150, 220) : C(70, 70, 130));
		fbRect(fb, x, y, 1, 1, c);
	}
	int wi = winnerIdx;
	int li = 1 - wi;
	if (wi < 0) { wi = 0; li = 1; }
	const CharDef *wd = &chars[fighters[wi].cid];
	const CharDef *ld = &chars[fighters[li].cid];

	textCenterSh(fb, 7, "WINNER", C(255, 222, 64), 2);
	textCenterShadow(fb, 22, wd->name, wd->cAccent, 5);
	textCenterShadow(fb, 60, "WINS!", C(255, 255, 255), 3);

	/* winner portrait with crown */
	int px = 54, py = 92;
	fbRect(fb, px - 4, py - 4, 40, 40, C(255, 222, 64));
	fbFrame(fb, px - 4, py - 4, 40, 40, C(255, 246, 180));
	drawPortrait(fb, fighters[wi].cid, px, py);
	for (int k = 0; k < 3; k++) fbRect(fb, px + 5 + k * 10, py - 11, 6, 8, C(255, 222, 64));
	fbRect(fb, px + 3, py - 5, 30, 3, C(255, 190, 40));
	textDraw(fb, px - 10, py + 40, wd->name, C(255, 236, 120), 1);
	char buf[40];
	sprintf(buf, "STOCKS %d", fighters[wi].stocks);
	textDraw(fb, px - 12, py + 50, buf, C(232, 236, 252), 1);

	/* runner-up */
	int lx = 166;
	fbRect(fb, lx - 3, py - 3, 38, 38, C(40, 34, 82));
	fbFrame(fb, lx - 3, py - 3, 38, 38, C(120, 114, 190));
	drawPortrait(fb, fighters[li].cid, lx, py);
	textDraw(fb, lx - 4, py + 38, ld->name, C(214, 218, 246), 1);
	sprintf(buf, "STOCKS %d", fighters[li].stocks);
	textDraw(fb, lx - 10, py + 48, buf, C(190, 194, 230), 1);

	int secs = matchTimer / 60;
	sprintf(buf, "TIME %d:%02d    KOs %d-%d", secs / 60, secs % 60, kos[0], kos[1]);
	textCenter(fb, 150, buf, C(210, 230, 255), 1);
	sprintf(buf, "DAMAGE DEALT %d%% - %d%%", dmgDealt[0], dmgDealt[1]);
	textCenter(fb, 161, buf, C(210, 230, 255), 1);
	textCenterSh(fb, 176, "A: REMATCH  B: MENU  X: NEW FIGHTERS", C(255, 236, 120), 1);
}

void draw_results_sub(u16 *fb)
{
	fbGradRect(fb, 0, 0, SW, SH, C(10, 10, 36), C(34, 20, 66));
	textCenterShadow(fb, 6, "MATCH RESULTS", C(255, 222, 64), 2);
	for (int i = 0; i < 2; i++) {
		Fighter *f = &fighters[i];
		const CharDef *d = &chars[f->cid];
		int x = i == 0 ? 6 : 130;
		int win = (i == winnerIdx);
		fbRect(fb, x, 22, 120, 130, win ? C(34, 30, 84) : C(20, 18, 54));
		fbFrame(fb, x, 22, 120, 130, win ? C(255, 222, 64) : C(90, 84, 160));
		textDraw(fb, x + 6, 26, i == 0 ? "PLAYER 1" : "CPU", i == 0 ? C(150, 230, 255) : C(255, 170, 130), 1);
		if (i == 1) {
			char lb[12];
			sprintf(lb, "LEVEL %d", selDiff);
			textRight(fb, x + 114, 26, lb, C(255, 200, 120), 1);
		}
		drawPortrait(fb, f->cid, x + 44, 36);
		textDraw(fb, x + (120 - textWidth(d->name, 2)) / 2, 72, d->name, d->cAccent, 2);
		const char *title = win ? "WINNER" : "RUNNER-UP";
		textDraw(fb, x + (120 - textWidth(title, 1)) / 2, 89, title, win ? C(255, 236, 120) : C(170, 174, 220), 1);
		char buf[32];
		sprintf(buf, "STOCKS LEFT  %d", f->stocks);
		textDraw(fb, x + 10, 103, buf, C(232, 236, 252), 1);
		sprintf(buf, "KOs  %d", kos[i]);
		textDraw(fb, x + 10, 115, buf, C(232, 236, 252), 1);
		sprintf(buf, "DAMAGE DEALT %d%%", dmgDealt[i]);
		textDraw(fb, x + 10, 127, buf, C(232, 236, 252), 1);
	}
	int secs = matchTimer / 60;
	char buf[48];
	sprintf(buf, "MATCH TIME  %d:%02d", secs / 60, secs % 60);
	textCenter(fb, 157, buf, C(200, 204, 240), 1);
	textCenter(fb, 169, "A: REMATCH - SAME FIGHTERS, STAGE AND LEVEL", C(236, 240, 255), 1);
	textCenter(fb, 181, "X: CHANGE FIGHTERS   B: MAIN MENU", C(236, 240, 255), 1);
}
