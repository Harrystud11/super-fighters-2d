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

static void panel(u16 *fb, int x, int y, int w, int h, u16 fill, u16 edge)
{
	fbRect(fb, x, y, w, h, fill);
	fbFrame(fb, x, y, w, h, edge);
}

static void draw_stars(u16 *fb, int tick, int n)
{
	for (int i = 0; i < n; i++) {
		unsigned h = (unsigned)(i * 2654435761u + 12345u) >> 8;
		int x = h % SW, y = (h >> 9) % (SH - 40);
		int tw = (tick + i * 17) & 63;
		u16 c = tw < 12 ? C(255, 255, 255) : (tw < 32 ? C(150, 150, 220) : C(70, 70, 130));
		fbRect(fb, x, y, (i % 5) == 0 ? 2 : 1, (i % 5) == 0 ? 2 : 1, c);
	}
}

static void wrap_text(u16 *fb, int x, int y, int maxChars, const char *s, u16 col, int lineH)
{
	char line[64];
	int n = 0, yy = y;
	const char *p = s;
	while (*p) {
		const char *w = p;
		while (*w && *w != ' ') w++;
		int wl = (int)(w - p);
		if (n > 0 && n + 1 + wl > maxChars) {
			line[n] = 0;
			textDraw(fb, x, yy, line, col, 1);
			yy += lineH;
			n = 0;
		}
		if (n > 0) line[n++] = ' ';
		for (int i = 0; i < wl && n < 62; i++) line[n++] = p[i];
		p = (*w == ' ') ? w + 1 : w;
	}
	if (n > 0) {
		line[n] = 0;
		textDraw(fb, x, yy, line, col, 1);
	}
}

static void stat_bar(u16 *fb, int x, int y, int value, int max, u16 col)
{
	for (int i = 0; i < max; i++) {
		fbRect(fb, x + i * 8, y, 6, 6, i < value ? col : C(44, 40, 78));
	}
}

static const char *short_role(int id)
{
	static const char *t[NUM_CHARS] = { "BALANCED", "SPEED", "POWER", "ZONER" };
	return t[id];
}

static const char *level_desc(int lv)
{
	static const char *d[11] = {
		"", "Barely moves or attacks.", "Slow and careless.", "Attacks now and then.",
		"Knows the basics.", "A fair fight.", "Shields and punishes.",
		"Fast, shields and recovers.", "Strong DI and combos.", "Rarely makes a mistake.",
		"No mercy. Perfect recovery."
	};
	if (lv < 1) lv = 1;
	if (lv > 10) lv = 10;
	return d[lv];
}

/* ------------------------------------------------------------- title ------- */

void draw_title_top(u16 *fb, int tick)
{
	fbGradRect(fb, 0, 0, SW, SH, C(12, 8, 44), C(76, 26, 112));
	draw_stars(fb, tick, 44);
	/* glow bands */
	fbBlendRect(fb, 0, 104, SW, 30, C(255, 110, 150), 7);

	textDrawShadow(fb, 55, 12, "SUPER", C(255, 222, 64), 5);
	textDrawShadow(fb, 34, 52, "FIGHTERS", C(242, 250, 255), 4);
	textDrawShadow(fb, 106, 84, "2D", C(255, 92, 116), 4);
	fbRect(fb, 12, 98, 88, 2, C(255, 92, 116));
	fbRect(fb, 156, 98, 88, 2, C(255, 92, 116));
	fbRect(fb, 12, 95, 60, 1, C(255, 200, 120));
	fbRect(fb, 184, 95, 60, 1, C(255, 200, 120));

	textCenter(fb, 118, "1 PLAYER  VS  CPU", C(150, 230, 255), 1);
	if ((tick >> 4) & 1)
		textCenterSh(fb, 132, "PRESS START", C(255, 236, 120), 2);

	/* little stage with two fighters */
	int gy = 162;
	fbRect(fb, 26, gy, 204, 6, C(64, 54, 124));
	fbRect(fb, 26, gy, 204, 2, C(146, 136, 226));
	fbFrame(fb, 26, gy, 204, 6, C(26, 20, 64));
	drawFighter(fb, CH_KAI, 44, gy, 1, POSE_IDLE, tick, 0);
	drawFighter(fb, CH_RAZE, 214, gy, -1, POSE_IDLE, tick + 9, 0);
	textCenter(fb, 180, "ORIGINAL HOMEBREW FOR NINTENDO DS", C(170, 170, 226), 1);
}

void draw_title_sub(u16 *fb)
{
	fbGradRect(fb, 0, 0, SW, SH, C(10, 8, 38), C(40, 18, 76));
	textCenterSh(fb, 6, "HOW TO PLAY", C(255, 222, 64), 2);
	panel(fb, 8, 26, 240, 100, C(20, 16, 56), C(96, 88, 170));

	static const char *rows[7][2] = {
		{"D-PAD", "MOVE"},
		{"A", "ATTACK - HOLD A DIRECTION TO AIM"},
		{"B", "SPECIAL MOVE"},
		{"L / R", "JUMP, PRESS AGAIN: DOUBLE JUMP"},
		{"X", "HOLD: SHIELD   +DIR: DODGE ROLL"},
		{"START", "PAUSE"},
		{"TOUCH", "ON-SCREEN BUTTONS + STATUS"},
	};
	for (int i = 0; i < 7; i++) {
		int y = 33 + i * 13;
		textDraw(fb, 16, y, rows[i][0], C(255, 236, 120), 1);
		textDraw(fb, 54, y, rows[i][1], C(235, 240, 255), 1);
		fbRect(fb, 12, y + 10, 232, 1, C(36, 32, 78));
	}
	textCenter(fb, 130, "KNOCK YOUR RIVAL OFF THE SCREEN EDGES TO", C(160, 230, 255), 1);
	textCenter(fb, 140, "TAKE A STOCK - LAST ONE STANDING WINS", C(160, 230, 255), 1);

	if ((frameCount >> 5) & 1)
		textCenterSh(fb, 168, "PRESS A OR START TO BEGIN", C(255, 236, 120), 1);
	textCenter(fb, 182, "4 FIGHTERS - 4 STAGES - CPU LEVEL 1 TO 10", C(150, 150, 210), 1);
}

/* ------------------------------------------------------- character select -- */

void draw_charselect_top(u16 *fb, int tick)
{
	fbGradRect(fb, 0, 0, SW, SH, C(18, 14, 56), C(56, 32, 104));
	draw_stars(fb, tick, 26);
	textCenterSh(fb, 6, "CHOOSE YOUR FIGHTER", C(255, 222, 64), 2);

	for (int i = 0; i < NUM_CHARS; i++) {
		const CharDef *d = &chars[i];
		int sel = (i == selChar);
		int x = 10 + i * 60;
		int y = 30 - (sel ? ((tick >> 3) & 1) : 0);
		u16 fill = sel ? C(84, 68, 156) : C(30, 26, 62);
		u16 edge = sel ? C(255, 224, 80) : C(96, 88, 158);
		panel(fb, x, y, 56, 72, fill, edge);
		if (sel) {
			fbFrame(fb, x - 1, y - 1, 58, 74, C(255, 160, 60));
			fbFrame(fb, x + 1, y + 1, 54, 70, C(255, 240, 160));
		}
		drawPortrait(fb, i, x + 12, y + 7);
		textDraw(fb, x + (56 - textWidth(d->name, 1)) / 2, y + 44, d->name, sel ? C(255, 255, 255) : C(210, 214, 240), 1);
		textDraw(fb, x + (56 - textWidth(short_role(i), 1)) / 2, y + 56, short_role(i), sel ? C(255, 232, 120) : C(140, 150, 200), 1);
	}
	if ((tick >> 4) & 1) {
		textDraw(fb, 2, 56, "<", C(255, 255, 255), 2);
		textDraw(fb, 246, 56, ">", C(255, 255, 255), 2);
	}

	/* pedestal and big preview of the selected fighter */
	const CharDef *d = &chars[selChar];
	fbRect(fb, 82, 172, 92, 7, C(58, 50, 118));
	fbRect(fb, 82, 172, 92, 2, C(150, 140, 230));
	fbFrame(fb, 82, 172, 92, 7, C(24, 18, 60));
	fbBlendRect(fb, 112, 179, 32, 3, C(0, 0, 0), 12);
	drawFighter(fb, selChar, 128, 172, 1, POSE_IDLE, tick, 0);
	textDraw(fb, 4, 162, "P1", C(255, 236, 120), 1);
	textDraw(fb, 4, 172, "YOUR", C(200, 204, 240), 1);
	textRight(fb, 252, 162, "CPU: RANDOM", C(170, 220, 255), 1);
	textRight(fb, 252, 172, "OTHER FIGHTER", C(150, 154, 210), 1);
	(void)d;
}

void draw_charselect_sub(u16 *fb)
{
	const CharDef *d = &chars[selChar];
	fbGradRect(fb, 0, 0, SW, SH, C(10, 10, 36), C(34, 20, 66));
	panel(fb, 4, 4, 248, 184, C(16, 14, 48), C(90, 84, 160));

	textDraw(fb, 12, 8, "FIGHTER", C(150, 154, 210), 1);
	textDrawShadow(fb, 12, 18, d->name, d->cAccent, 3);
	textDraw(fb, 12, 44, d->role, C(255, 232, 120), 1);
	wrap_text(fb, 12, 56, 40, d->bio, C(226, 230, 250), 10);

	drawPortrait(fb, selChar, 214, 10);

	static const char *labels[3] = { "SPEED", "POWER", "WEIGHT" };
	int vals[3] = { d->barSpeed, d->barPower, d->barWeight };
	u16 cols[3] = { C(90, 210, 255), C(255, 110, 110), C(255, 214, 90) };
	for (int i = 0; i < 3; i++) {
		int y = 86 + i * 14;
		textDraw(fb, 12, y + 1, labels[i], C(226, 230, 250), 1);
		stat_bar(fb, 56, y + 1, vals[i], 10, cols[i]);
		char buf[8];
		sprintf(buf, "%d", vals[i]);
		textDraw(fb, 142, y + 1, buf, C(226, 230, 250), 1);
	}

	fbRect(fb, 12, 130, 232, 1, C(60, 54, 112));
	textDraw(fb, 12, 136, "B SPECIAL:", C(255, 232, 120), 1);
	textDraw(fb, 78, 136, d->specialName, C(255, 255, 255), 1);
	textDraw(fb, 12, 148, "A: ATTACK  UP+A: UP HIT  SIDE+A: STRONG", C(200, 208, 246), 1);
	textDraw(fb, 12, 158, "B: SPECIAL  L/R: JUMP X2  X: SHIELD", C(200, 208, 246), 1);
	textDraw(fb, 12, 168, "DOWN+JUMP DROPS THROUGH A PLATFORM", C(200, 208, 246), 1);
	if ((frameCount >> 4) & 1)
		textDraw(fb, 12, 180, "LEFT/RIGHT: PICK   A: OK   B: BACK", C(255, 236, 120), 1);
}

/* ----------------------------------------------------------- stage select -- */

void draw_stageselect_top(u16 *fb, int tick)
{
	fbGradRect(fb, 0, 0, SW, SH, C(14, 12, 48), C(48, 28, 92));
	draw_stars(fb, tick, 22);
	textCenterSh(fb, 5, "CHOOSE A STAGE", C(255, 222, 64), 2);

	draw_stage_preview(fb, selStage, 38, 26, 180, 100, frameCount);
	const StageDef *s = &stages[selStage];
	if ((tick >> 4) & 1) {
		textDrawShadow(fb, 12, 62, "<", C(255, 255, 255), 2);
		textDrawShadow(fb, 232, 62, ">", C(255, 255, 255), 2);
	}
	textCenterSh(fb, 132, s->name, s->accent, 2);
	textCenter(fb, 152, s->sub, C(255, 232, 120), 1);
	char buf[40];
	sprintf(buf, "%s  VS  %s (CPU)", chars[selChar].name, chars[cpuChar].name);
	textCenter(fb, 168, buf, C(236, 240, 255), 1);
	sprintf(buf, "STAGE %d OF %d", selStage + 1, NUM_STAGES);
	textCenter(fb, 180, buf, C(150, 154, 210), 1);
}

void draw_stageselect_sub(u16 *fb)
{
	const StageDef *s = &stages[selStage];
	fbGradRect(fb, 0, 0, SW, SH, C(10, 10, 36), C(34, 20, 66));
	panel(fb, 4, 4, 248, 184, C(16, 14, 48), C(90, 84, 160));

	textDraw(fb, 12, 8, "STAGE DETAILS", C(150, 154, 210), 1);
	textDrawShadow(fb, 12, 22, s->name, s->accent, 3);
	wrap_text(fb, 12, 48, 36, s->desc, C(230, 234, 252), 11);

	/* layout summary */
	fbRect(fb, 12, 78, 232, 1, C(60, 54, 112));
	textDraw(fb, 12, 84, "LAYOUT", C(255, 232, 120), 1);
	char buf[48];
	sprintf(buf, "%d FLOATING PLATFORM%s", s->nPlat, s->nPlat == 1 ? "" : "S");
	textDraw(fb, 60, 84, s->nPlat ? buf : "FLAT - NO FLOATING PLATFORMS", C(230, 234, 252), 1);
	int moving = 0;
	for (int i = 0; i < s->nPlat; i++) if (s->pdef[i].axis) moving++;
	if (moving) textDraw(fb, 60, 95, "PLATFORMS MOVE ON THEIR OWN", C(255, 180, 120), 1);
	if (s->hazard) textDraw(fb, 60, 106, "FIRE GEYSERS: TWO VENTS", C(255, 120, 90), 1);
	else textDraw(fb, 60, 106, "NO STAGE HAZARDS", C(170, 200, 230), 1);

	/* both fighters */
	fbRect(fb, 12, 120, 232, 1, C(60, 54, 112));
	drawPortrait(fb, selChar, 14, 126);
	textDraw(fb, 52, 130, chars[selChar].name, C(255, 255, 255), 1);
	textDraw(fb, 52, 142, "PLAYER 1", C(150, 230, 255), 1);
	drawPortrait(fb, cpuChar, 210, 126);
	sprintf(buf, "%s LV %d", chars[cpuChar].name, selDiff);
	textRight(fb, 204, 130, buf, C(255, 255, 255), 1);
	textRight(fb, 204, 142, "CPU", C(255, 160, 130), 1);
	textCenterShadow(fb, 130, "VS", C(255, 222, 64), 2);

	if ((frameCount >> 4) & 1)
		textCenter(fb, 176, "LEFT/RIGHT: STAGE   A: OK   B: BACK", C(255, 236, 120), 1);
}

/* ------------------------------------------------------------- difficulty -- */

void draw_diff_top(u16 *fb, int tick)
{
	fbGradRect(fb, 0, 0, SW, SH, C(16, 12, 50), C(52, 26, 96));
	draw_stars(fb, tick, 24);
	textCenterSh(fb, 6, "CPU DIFFICULTY", C(255, 222, 64), 2);

	/* big level number */
	char buf[16];
	sprintf(buf, "%d", selDiff);
	int w = textWidth(buf, 6);
	textDrawShadow(fb, (SW - w) / 2, 30, buf, selDiff >= 8 ? C(255, 110, 100) : (selDiff >= 5 ? C(255, 210, 90) : C(140, 240, 150)), 6);
	textCenterSh(fb, 80, ai_level_name(selDiff), C(255, 255, 255), 2);

	/* slider: 10 segments */
	u16 segc[10] = {
		C(80, 210, 110), C(100, 215, 100), C(130, 220, 90), C(170, 220, 80), C(210, 210, 70),
		C(240, 190, 70), C(250, 160, 60), C(250, 130, 60), C(245, 95, 65), C(235, 70, 80)
	};
	int bx = 24, by = 112;
	for (int i = 0; i < 10; i++) {
		int x = bx + i * 21;
		fbRect(fb, x, by, 19, 10, i < selDiff ? segc[i] : C(40, 36, 74));
		fbFrame(fb, x, by, 19, 10, i < selDiff ? C(250, 250, 255) : C(70, 64, 120));
	}
	int mx = bx + (selDiff - 1) * 21 + 9;
	/* pointer triangle above the current segment */
	for (int k = 0; k < 5; k++) fbRect(fb, mx - 4 + k, by - 8 + k * 2, 9 - k * 2, 2, C(255, 255, 255));
	textDraw(fb, bx, by - 12, "1", C(200, 204, 240), 1);
	textRight(fb, bx + 208, by - 12, "10", C(200, 204, 240), 1);

	textCenter(fb, 128, level_desc(selDiff), C(200, 230, 255), 1);

	/* stocks row */
	char sb[20];
	sprintf(sb, "STOCKS EACH: %d", selStocks);
	int sw = textWidth(sb, 1);
	int sx = (SW - sw) / 2 - 14;
	textDraw(fb, sx, 146, sb, C(255, 236, 120), 1);
	for (int i = 0; i < selStocks; i++) {
		int x = sx + sw + 10 + i * 9;
		fbCircle(fb, x, 149, 3, C(255, 110, 110));
		fbCircle(fb, x, 149, 1, C(255, 240, 240));
	}
	textCenter(fb, 162, "UP/DOWN: NUMBER OF STOCKS (1-5)", C(160, 164, 220), 1);
	textCenterSh(fb, 176, "LEFT/RIGHT: LEVEL   A: FIGHT   B: BACK", C(255, 236, 120), 1);
}

void draw_diff_sub(u16 *fb)
{
	fbGradRect(fb, 0, 0, SW, SH, C(10, 10, 36), C(34, 20, 66));
	panel(fb, 4, 4, 248, 184, C(16, 14, 48), C(90, 84, 160));
	textCenterShadow(fb, 9, "WHAT THE LEVEL CHANGES", C(255, 222, 64), 1);

	static const char *names[6] = { "REACTION", "ATTACK RATE", "DODGING", "RECOVERY", "DI", "FOOTWORK" };
	static const char *notes[6] = {
		"DECIDES FASTER", "ATTACKS MORE", "SHIELDS/DODGES",
		"RECOVERS WELL", "ESCAPES LAUNCHES", "MOVES SMARTLY"
	};
	u16 cols[6] = { C(90, 210, 255), C(255, 120, 110), C(150, 240, 150), C(255, 214, 90), C(220, 140, 255), C(120, 230, 220) };
	for (int i = 0; i < 6; i++) {
		int y = 24 + i * 20;
		int v = ai_stat(i, selDiff);
		textDraw(fb, 12, y, names[i], C(236, 240, 255), 1);
		stat_bar(fb, 12, y + 10, v, 10, cols[i]);
		char buf[12];
		sprintf(buf, "%d/10", v);
		textDraw(fb, 100, y + 9, buf, C(200, 204, 240), 1);
		textDraw(fb, 138, y + 4, notes[i], C(170, 190, 230), 1);
	}
	fbRect(fb, 12, 146, 232, 1, C(60, 54, 112));
	char buf[48];
	sprintf(buf, "LEVEL %d: %s", selDiff, ai_level_name(selDiff));
	textDraw(fb, 12, 152, buf, C(255, 236, 120), 1);
	textDraw(fb, 12, 164, level_desc(selDiff), C(230, 234, 252), 1);
	textDraw(fb, 12, 180, "LEVEL 1: EASY  -  LEVEL 10: VERY HARD", C(150, 154, 210), 1);
}
