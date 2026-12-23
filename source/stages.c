#include "game.h"

const StageDef stages[NUM_STAGES] = {
	/* 0: battlefield style */
	{ "SKY TEMPLE", "FLOATING SHRINE", "Three calm platforms. A fair fight for any fighter.", 0, 46, 210, 146, 3,
	  { {74, 112, 34, 0, 0, 0}, {148, 112, 34, 0, 0, 0}, {101, 80, 54, 0, 0, 0} },
	  C(24, 28, 96), C(252, 150, 110), C(255, 214, 120), C(120, 220, 140), C(96, 98, 150), C(30, 30, 64) },
	/* 1: flat, no platforms */
	{ "FLAT CORE", "NO PLATFORMS", "One flat stage. Pure fighting and clean recoveries.", 0, 40, 216, 140, 0,
	  { {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0} },
	  C(8, 6, 24), C(44, 18, 78), C(80, 240, 255), C(120, 240, 255), C(40, 66, 112), C(16, 24, 54) },
	/* 2: moving lifts */
	{ "TWIN LIFTS", "MOVING PLATFORMS", "Two lifts travel on their own. Time your jumps.", 0, 54, 202, 148, 3,
	  { {59, 106, 36, 1, 36, 3}, {164, 96, 34, 2, 26, 2}, {110, 78, 36, 0, 0, 0} },
	  C(40, 20, 90), C(255, 150, 80), C(255, 200, 90), C(255, 208, 100), C(120, 74, 62), C(56, 34, 44) },
	/* 3: hazard stage */
	{ "MAGMA PIT", "FIRE GEYSERS", "Two vents blast flame. Stay off the glowing spots.", 1, 48, 208, 146, 2,
	  { {70, 110, 34, 0, 0, 0}, {152, 110, 34, 0, 0, 0}, {0, 0, 0, 0, 0, 0} },
	  C(30, 6, 10), C(170, 44, 10), C(255, 140, 40), C(255, 150, 50), C(66, 38, 44), C(24, 14, 20) },
};

Plat plats[NUM_PLATS];
int platCount;

void stage_select(int idx)
{
	const StageDef *s = &stages[idx];
	platCount = 1 + s->nPlat;
	plats[0].x = s->mainX0;
	plats[0].y = s->mainY;
	plats[0].w = s->mainX1 - s->mainX0;
	plats[0].baseX = plats[0].x;
	plats[0].baseY = plats[0].y;
	plats[0].axis = 0;
	plats[0].range = 0;
	plats[0].phase = 0;
	plats[0].speed = 0;
	plats[0].dx = 0;
	plats[0].dy = 0;
	for (int i = 0; i < s->nPlat; i++) {
		Plat *p = &plats[1 + i];
		p->x = p->baseX = s->pdef[i].x;
		p->y = p->baseY = s->pdef[i].y;
		p->w = s->pdef[i].w;
		p->axis = s->pdef[i].axis;
		p->range = s->pdef[i].range;
		p->speed = s->pdef[i].speed;
		p->phase = (p->axis == 2) ? (p->range * FP / 2) : 0;
		p->dx = 0;
		p->dy = 0;
	}
	for (int i = platCount; i < NUM_PLATS; i++) {
		plats[i].x = plats[i].y = plats[i].w = 0;
		plats[i].dx = plats[i].dy = 0;
	}
}

void stage_update(void)
{
	for (int i = 1; i < platCount; i++) {
		Plat *p = &plats[i];
		int ox = p->x, oy = p->y;
		if (p->axis != 0 && p->range > 0) {
			int period = 2 * p->range * FP;
			p->phase += p->speed;
			if (p->phase >= period) p->phase -= period;
			int off = p->phase < p->range * FP ? p->phase : period - p->phase;
			if (p->axis == 1) p->x = p->baseX + (off >> 4);
			else p->y = p->baseY + (off >> 4);
		}
		p->dx = p->x - ox;
		p->dy = p->y - oy;
	}
}

/* ----------------------------------------------------------------- drawing -- */

static void draw_platform(u16 *fb, int x, int y, int w, int thick, u16 top, u16 body, u16 edge)
{
	if (w <= 0) return;
	fbRect(fb, x, y, w, thick, body);
	fbRect(fb, x, y, w, 2, edge);
	fbRect(fb, x, y + 2, w, 3, top);
	fbFrame(fb, x, y, w, thick, edge);
	/* rivets along the bottom edge */
	for (int i = x + 5; i < x + w - 3; i += 11)
		fbRect(fb, i, y + thick - 4, 2, 2, edge);
}

/* The backdrop is split in two parts. The static part is painted once into a
 * RAM buffer and copied to the top screen with DMA every frame (writes to
 * VRAM are slow on the ARM9 bus, so this is much faster than redrawing).
 * The dynamic part (clouds, stars, embers) is drawn on top each frame. */
static u16 bgBuf[SW * SH] __attribute__((aligned(4)));
static int bgBufIdx = -1;

static void draw_stage_bg_static(u16 *fb, int idx)
{
	const StageDef *s = &stages[idx];
	fbGradRect(fb, 0, 0, SW, SH, s->skyTop, s->skyBot);

	if (idx == 0) {
		/* sun and far mountains */
		fbCircle(fb, 196, 104, 24, C(255, 214, 140));
		fbCircle(fb, 196, 104, 16, C(255, 244, 200));
		fbCircle(fb, 40, 236, 86, C(92, 62, 132));
		fbCircle(fb, 218, 244, 96, C(80, 52, 120));
		fbCircle(fb, 130, 262, 92, C(104, 72, 144));
	} else if (idx == 1) {
		/* planet and horizon glow */
		fbCircle(fb, 62, 56, 28, C(46, 98, 170));
		fbCircle(fb, 54, 48, 20, C(84, 148, 214));
		fbCircle(fb, 74, 64, 22, s->skyTop);
		fbCircle(fb, 74, 62, 20, s->skyTop);
		fbBlendRect(fb, 0, 120, SW, 60, C(60, 30, 120), 12);
	} else if (idx == 2) {
		/* skyline */
		for (int i = 0; i < 16; i++) {
			unsigned h = (unsigned)(i * 40503u + 17u);
			int w = 12 + (h % 12);
			int bh = 28 + ((h >> 4) % 70);
			int x = i * 17 - 6;
			fbRect(fb, x, SH - bh, w, bh, C(52, 30, 72));
			for (int wy = SH - bh + 4; wy < SH - 6; wy += 7)
				for (int wx = x + 3; wx < x + w - 3; wx += 6)
					if (((wx + wy + i) & 3) == 0) fbRect(fb, wx, wy, 2, 3, C(255, 190, 100));
		}
		fbRect(fb, 0, 178, SW, 14, C(34, 18, 52));
	} else {
		/* magma pit pillars and lava glow */
		for (int i = 0; i < 7; i++) {
			int x = 12 + i * 39;
			int hgt = 34 + ((i * 37) % 40);
			for (int k = 0; k < hgt; k++) {
				int wdt = 3 + k / 3;
				fbRect(fb, x - wdt, SH - k - 1, wdt * 2, 1, C(38, 16, 20));
			}
		}
		fbGradRect(fb, 0, 172, SW, 20, C(150, 40, 12), C(255, 170, 40));
	}
}

static void draw_stage_bg_dyn(u16 *fb, int idx, int tick)
{
	if (idx == 0) {
		/* drifting clouds */
		for (int i = 0; i < 4; i++) {
			int cx = (i * 91 + (tick >> 3)) % (SW + 70) - 35;
			int cy = 34 + i * 21;
			u16 c = C(250, 196, 176);
			fbCircle(fb, cx, cy, 9, c);
			fbCircle(fb, cx + 10, cy - 3, 11, c);
			fbCircle(fb, cx + 22, cy, 8, c);
			fbRect(fb, cx - 8, cy, 38, 9, c);
		}
	} else if (idx == 1) {
		/* twinkling stars */
		for (int i = 0; i < 48; i++) {
			unsigned h = (unsigned)(i * 2654435761u) >> 8;
			int x = h % SW, y = (h >> 9) % 120;
			int tw = (tick + i * 13) & 63;
			u16 c = tw < 16 ? C(255, 255, 255) : (tw < 34 ? C(170, 180, 230) : C(90, 96, 150));
			fbRect(fb, x, y, (i & 3) == 0 ? 2 : 1, (i & 3) == 0 ? 2 : 1, c);
		}
	} else if (idx == 3) {
		/* lava bubbles and embers */
		for (int i = 0; i < 6; i++) {
			int x = (i * 47 + ((tick >> 1) % 47)) % SW;
			int y = 182 - ((tick + i * 19) & 7);
			fbCircle(fb, x, y, 3, C(255, 230, 120));
		}
		for (int i = 0; i < 5; i++) {
			int x = (i * 61 + 20) % SW;
			int y = 160 - (((tick >> 1) + i * 23) % 120);
			fbRect(fb, x, y, 2, 2, C(255, 120, 30));
		}
	}
}

void stage_bg_prepare(int idx)
{
	if (idx != bgBufIdx) {
		draw_stage_bg_static(bgBuf, idx);
		bgBufIdx = idx;
	}
}

void draw_stage_bg(u16 *fb, int idx, int tick)
{
	stage_bg_prepare(idx);
	dmaCopyWords(3, bgBuf, fb, SW * SH * 2);
	draw_stage_bg_dyn(fb, idx, tick);
}

void draw_stage_plats(u16 *fb, int idx, int tick)
{
	const StageDef *s = &stages[idx];
	/* main platform with a little pedestal */
	int mw = plats[0].w, mx = plats[0].x, my = plats[0].y;
	u16 top = s->platTop, body = s->platBody, edge = s->platEdge;
	draw_platform(fb, mx, my, mw, 16, top, body, edge);
	fbRect(fb, mx + 8, my + 16, mw - 16, 4, edge);
	fbRect(fb, mx + 24, my + 20, mw - 48, 4, body);
	fbRect(fb, mx + 44, my + 24, mw - 88, 3, edge);

	for (int i = 1; i < platCount; i++) {
		Plat *p = &plats[i];
		draw_platform(fb, p->x, p->y, p->w, 8, top, body, edge);
		if (p->axis == 1) {
			/* thruster glows under moving lift */
			int gx = p->x + p->w / 2;
			fbRect(fb, gx - 8, p->y + 8, 4, 3, C(255, 190, 80));
			fbRect(fb, gx + 4, p->y + 8, 4, 3, C(255, 190, 80));
		} else if (p->axis == 2) {
			/* lift cable */
			fbRect(fb, p->x + p->w / 2 - 1, 0, 2, p->y, edge);
		}
	}

	if (s->hazard) {
		for (int v = 0; v < 2; v++) {
			int vx = v == 0 ? 92 : 164;
			int ph = (tick % 330) - (v == 0 ? 0 : 165);
			if (ph < 0) ph += 330;
			int ventY = my;
			/* vent plate */
			fbRect(fb, vx - 12, ventY, 24, 3, C(255, 140, 40));
			fbRect(fb, vx - 8, ventY + 1, 16, 2, C(255, 220, 130));
			if (ph >= 280) {
				/* warning blink */
				if ((tick >> 2) & 1) {
					fbRect(fb, vx - 10, ventY - 2, 20, 2, C(255, 230, 120));
					fbCircle(fb, vx, ventY - 6, 2, C(255, 200, 80));
				}
			} else if (ph < 46) {
				/* eruption */
				int hgt = 62;
				fbRect(fb, vx - 12, ventY - hgt, 24, hgt, C(255, 130, 30));
				fbRect(fb, vx - 7, ventY - hgt + 4, 14, hgt - 4, C(255, 200, 60));
				fbRect(fb, vx - 3, ventY - hgt + 8, 6, hgt - 8, C(255, 250, 190));
				for (int k = 0; k < 5; k++) {
					int sy = ventY - ((tick * 3 + k * 23) % hgt);
					int sx = vx + ((k * 11) % 17) - 8;
					fbRect(fb, sx, sy, 2, 2, C(255, 250, 200));
				}
			}
		}
	}
}

/* Small schematic of a stage for the stage select screen. */
void draw_stage_preview(u16 *fb, int idx, int x, int y, int w, int h, int tick)
{
	const StageDef *s = &stages[idx];
	int saveTop = 0;
	(void)saveTop;
	/* sky */
	fbGradRect(fb, x, y, w, h, s->skyTop, s->skyBot);
	/* simple backdrop markers */
	if (idx == 0) {
		fbCircle(fb, x + w - 26, y + 26, 10, C(255, 224, 150));
		fbCircle(fb, x + 18, y + h - 8, 22, C(92, 62, 132));
	} else if (idx == 1) {
		for (int i = 0; i < 14; i++) {
			int sx = x + ((i * 53) % (w - 6)) + 2;
			int sy = y + ((i * 29) % (h - 30)) + 3;
			fbRect(fb, sx, sy, 1, 1, C(230, 230, 255));
		}
		fbCircle(fb, x + 24, y + 24, 9, C(70, 130, 200));
	} else if (idx == 2) {
		for (int i = 0; i < 8; i++) {
			int bh = 10 + ((i * 13) % 14);
			fbRect(fb, x + i * (w / 8), y + h - bh, w / 8 - 1, bh, C(52, 30, 72));
		}
	} else {
		fbGradRect(fb, x, y + h - 12, w, 12, C(150, 40, 12), C(255, 170, 40));
	}
	/* scale world x: 0..256 -> 0..w ; world y: 56..192 -> 0..h */
	int sx = w, sy = h;
#define PX(wx) (x + ((wx) * sx) / 256)
#define PY(wy) (y + (((wy) - 52) * sy) / 148)
	/* main */
	fbRect(fb, PX(s->mainX0), PY(s->mainY), PX(s->mainX1) - PX(s->mainX0), 5, s->platBody);
	fbRect(fb, PX(s->mainX0), PY(s->mainY), PX(s->mainX1) - PX(s->mainX0), 2, s->platTop);
	fbFrame(fb, PX(s->mainX0), PY(s->mainY), PX(s->mainX1) - PX(s->mainX0), 5, s->platEdge);
	for (int i = 0; i < s->nPlat; i++) {
		int px = s->pdef[i].x, py = s->pdef[i].y, pw = s->pdef[i].w;
		if (s->pdef[i].axis == 1) px += ((tick >> 4) % 24) - 12;
		if (s->pdef[i].axis == 2) py += ((tick >> 4) % 16) - 8;
		fbRect(fb, PX(px), PY(py), (pw * sx) / 256, 3, s->platBody);
		fbRect(fb, PX(px), PY(py), (pw * sx) / 256, 1, s->platTop);
	}
	if (s->hazard) {
		for (int v = 0; v < 2; v++) {
			int vx = v == 0 ? 92 : 164;
			int ph = (tick % 330) - (v == 0 ? 0 : 165);
			if (ph < 0) ph += 330;
			u16 hc = ph < 46 ? C(255, 240, 170) : (((tick >> 2) & 1) ? C(255, 160, 50) : C(180, 70, 20));
			int hh = ph < 46 ? 12 : 3;
			fbRect(fb, PX(vx) - 2, PY(s->mainY) - hh, 4, hh, C(255, 255, 255));
		}
	}
	fbFrame(fb, x, y, w, h, C(255, 255, 255));
#undef PX
#undef PY
}
