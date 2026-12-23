#include "game.h"

/* ------------------------------------------------------------- match draw -- */

static void draw_shadow(u16 *fb, Fighter *f)
{
	int cx = f->x >> 4;
	if (f->onGround >= 0) {
		fbBlendRect(fb, cx - 8, (f->y >> 4) - 1, 16, 2, C(0, 0, 0), 12);
		return;
	}
	int best = 9999;
	for (int i = 0; i < platCount; i++) {
		Plat *p = &plats[i];
		if (cx < p->x - 4 || cx > p->x + p->w + 4) continue;
		if (p->y >= (f->y >> 4) && p->y < best) best = p->y;
	}
	if (best < 9999) fbBlendRect(fb, cx - 7, best, 14, 2, C(0, 0, 0), 12);
}

void draw_fighters(u16 *fb)
{
	for (int i = 0; i < 2; i++) {
		Fighter *f = &fighters[i];
		if (!f->active || f->state == ST_OUT || f->state == ST_DEAD) continue;
		if (f->invuln > 0 && (f->invuln & 4)) continue;
		const CharDef *d = &chars[f->cid];
		int cx = f->x >> 4, gy = f->y >> 4;
		int pose = POSE_IDLE;
		if (f->state == ST_ATTACK || (f->state == ST_SPECIAL && d->special == SP_SPIN)) pose = POSE_ATTACK;
		else if (f->state == ST_SPECIAL) pose = POSE_SPECIAL;
		else if (f->state == ST_HITSTUN || f->state == ST_STUN) pose = POSE_HURT;
		else if (f->onGround < 0) pose = POSE_JUMP;
		else if (iabs(f->vx) > 6) pose = POSE_RUN;

		draw_shadow(fb, f);

		/* dash streak behind the body */
		if (f->state == ST_SPECIAL && d->special == SP_DASH) {
			for (int k = 1; k <= 3; k++) {
				int sx = cx - f->facing * (k * 9 + 6);
				fbBlendRect(fb, sx - 2, gy - d->bodyH + 4, 4, d->bodyH - 8, d->cAccent, 22 - k * 5);
			}
		}
		/* spin arcs */
		if (f->state == ST_SPECIAL && d->special == SP_SPIN) {
			int ph = (frameCount * 3) & 15;
			fbRing(fb, cx, gy - d->bodyH / 2, 20, 2, d->cAccent);
			fbRect(fb, cx - 2, gy - d->bodyH / 2 - 22 + ph, 4, 4, C(255, 255, 255));
		}

		drawFighter(fb, f->cid, cx, gy, f->facing, pose, f->animT, f->flash > 2);

		if (f->state == ST_SHIELD) {
			int r = 18 + f->shieldHP * 4 / 1000;
			fbRing(fb, cx, gy - 15, r, 2, C(80, 220, 255));
			fbRing(fb, cx, gy - 15, r - 3, 1, C(210, 250, 255));
		}
		if (f->state == ST_DODGE) fbRing(fb, cx, gy - 15, 17, 1, C(200, 200, 255));
		if (f->invuln > 0) fbRing(fb, cx, gy - 15, 19 + ((frameCount >> 1) & 1), 1, C(255, 255, 170));
		if (f->state == ST_STUN) {
			for (int k = 0; k < 3; k++) {
				int a = (frameCount * 4 + k * 40) & 63;
				int sx = cx + ((a < 32) ? a - 16 : 16 - a) / 2;
				fbRect(fb, sx, gy - d->bodyH - 7 + k * 2, 2, 2, C(255, 230, 90));
			}
		}
	}
}

void draw_projectiles(u16 *fb)
{
	for (int i = 0; i < MAX_PROJ; i++) {
		Proj *p = &projs[i];
		if (!p->active) continue;
		int x = p->x >> 4, y = p->y >> 4;
		int dir = p->vx >= 0 ? 1 : -1;
		fbBlendRect(fb, dir > 0 ? x - 22 : x, y - 2, 22, 4, C(60, 200, 240), 16);
		fbCircle(fb, x, y, 8, C(40, 170, 220));
		fbCircle(fb, x, y, 6, C(70, 230, 250));
		fbCircle(fb, x, y, 3, C(220, 255, 255));
		fbCircle(fb, x + dir * 2, y, 2, C(255, 255, 255));
		for (int k = 0; k < 2; k++) {
			int a = (frameCount * 5 + k * 90) & 255;
			int ox = (a < 128 ? a - 64 : 64 - a) / 8;
			fbRect(fb, x + ox, y - 9 + k * 17, 2, 2, C(200, 255, 255));
		}
	}
}

void draw_fx(u16 *fb)
{
	for (int i = 0; i < MAX_FX; i++) {
		Fx *p = &fxs[i];
		if (!p->active) continue;
		int age = p->maxLife - p->life;
		switch (p->type) {
		case FX_DOT: {
			int s = p->size;
			if (age > p->maxLife * 2 / 3) s = 1;
			fbRect(fb, p->x - s / 2, p->y - s / 2, s, s, p->col);
			break;
		}
		case FX_STAR: {
			int r = p->size * p->life / p->maxLife + 2;
			fbLine(fb, p->x - r, p->y, p->x + r, p->y, p->col);
			fbLine(fb, p->x, p->y - r, p->x, p->y + r, p->col);
			int h = r * 3 / 4;
			fbLine(fb, p->x - h / 2, p->y - h / 2, p->x + h / 2, p->y + h / 2, C(255, 255, 255));
			fbLine(fb, p->x - h / 2, p->y + h / 2, p->x + h / 2, p->y - h / 2, C(255, 255, 255));
			if (r > 5) fbCircle(fb, p->x, p->y, r / 3, C(255, 255, 255));
			break;
		}
		case FX_RING: {
			int r = 3 + age * p->size / p->maxLife;
			fbRing(fb, p->x, p->y, r, p->life > 5 ? 2 : 1, p->col);
			break;
		}
		}
	}
}
