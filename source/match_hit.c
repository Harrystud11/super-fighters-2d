#include "match_internal.h"

/* ------------------------------------------------------------ hit checks -- */

void check_attacks(int ai)
{
	int di = 1 - ai;
	Fighter *att = &fighters[ai];
	Fighter *def = &fighters[di];
	if (!att->active || !def->active) return;
	if (att->hitlag > 0) return;
	if (def->state == ST_DEAD || def->state == ST_OUT || def->invuln > 0) return;
	if (def->state == ST_DODGE && def->stTimer > 2) return;

	int dw = chars[def->cid].bodyW / 2 + 3, dh = chars[def->cid].bodyH + 2;
	int dx0 = (def->x >> 4) - dw, dx1 = (def->x >> 4) + dw + 1;
	int dy0 = (def->y >> 4) - dh, dy1 = (def->y >> 4) + 1;

	int hx0, hy0, hx1, hy1;

	if (att->state == ST_ATTACK) {
		if (att->moveHit) return;
		const AtkDef *a = &atk_def[att->cid][att->move];
		int el = a->dur - att->stTimer;
		if (el < a->hit || el > a->hit + 5) return;
		attack_box(att, a, &hx0, &hy0, &hx1, &hy1);
		if (overlap(hx0, hy0, hx1, hy1, dx0, dy0, dx1, dy1)) {
			att->moveHit = 1;
			int pow = a->dmg >= 13 ? 2 : (a->dmg >= 8 ? 1 : 0);
			apply_hit(att, ai, def, di, att->facing, a->dmg, a->kbBase, a->kbGrow, a->kx, a->ky,
			          a->dmg >= 13 ? 5 : 3, pow);
		}
		return;
	}
	if (att->state != ST_SPECIAL) return;
	const CharDef *d = &chars[att->cid];
	int cx = att->x >> 4, gy = att->y >> 4, bh = chars[att->cid].bodyH, el;

	switch (d->special) {
	case SP_DASH:
		el = 15 - att->stTimer;
		if (el < 3 || el > 12 || att->moveHit) return;
		if (att->facing > 0) { hx0 = cx - 4; hx1 = cx + 28; } else { hx0 = cx - 28; hx1 = cx + 4; }
		hy0 = gy - bh; hy1 = gy + 2;
		if (overlap(hx0, hy0, hx1, hy1, dx0, dy0, dx1, dy1)) {
			att->moveHit = 1;
			apply_hit(att, ai, def, di, att->facing, 8, 20, 26, 10, 4, 4, 1);
		}
		break;
	case SP_SPIN:
		el = 20 - att->stTimer;
		if (el < 2 || el > 17 || att->moveHit > 0) return;
		hx0 = cx - 22; hx1 = cx + 22; hy0 = gy - bh - 6; hy1 = gy + 4;
		if (overlap(hx0, hy0, hx1, hy1, dx0, dy0, dx1, dy1)) {
			int last = (el >= 13);
			att->moveHit = 5;
			apply_hit(att, ai, def, di, att->facing, last ? 5 : 3, last ? 24 : 8, last ? 36 : 5,
			          5, last ? 8 : 5, last ? 5 : 2, last ? 2 : 0);
		}
		break;
	case SP_SLAM:
		if (att->move != 1 || att->moveHit) return;
		hx0 = cx - 12; hx1 = cx + 12; hy0 = gy - bh - 4; hy1 = gy + 3;
		if (overlap(hx0, hy0, hx1, hy1, dx0, dy0, dx1, dy1)) {
			att->moveHit = 1;
			apply_hit(att, ai, def, di, att->facing, 12, 26, 34, 3, 9, 4, 2);
		}
		break;
	case SP_BEAM:
		break;
	}
}

void update_projectiles(void)
{
	for (int i = 0; i < MAX_PROJ; i++) {
		Proj *p = &projs[i];
		if (!p->active) continue;
		p->x += p->vx;
		p->life--;
		int dir = p->vx >= 0 ? 1 : -1;
		if ((frameCount & 1) == 0)
			spawn_fx((p->x >> 4) - dir * 10, (p->y >> 4) + irnd(5) - 2, 0, 0, 8, FX_DOT, 2, C(120, 240, 255));
		int px = p->x >> 4, py = p->y >> 4;
		Fighter *def = &fighters[1 - p->owner];
		if (def->active && def->state != ST_DEAD && def->state != ST_OUT && def->invuln <= 0) {
			int dw = chars[def->cid].bodyW / 2 + 5, dh = chars[def->cid].bodyH + 4;
			if (p->x > def->x - dw * FP && p->x < def->x + dw * FP &&
			    p->y > def->y - dh * FP && p->y < def->y + 4 * FP) {
				apply_hit(&fighters[p->owner], p->owner, def, 1 - p->owner, dir, p->dmg, p->kbBase, p->kbGrow, 10, 3, 3, 1);
				p->active = 0;
				spawn_fx(px, py, 0, 0, 10, FX_STAR, 14, C(160, 250, 255));
				continue;
			}
		}
		if (py >= plats[0].y + 2 && py < plats[0].y + 16 && px >= plats[0].x && px <= plats[0].x + plats[0].w) {
			p->active = 0;
			spawn_fx(px, py, 0, 0, 8, FX_STAR, 10, C(160, 250, 255));
			continue;
		}
		if (p->life <= 0 || px < -24 || px > SW + 24 || py < -24 || py > SH + 24) p->active = 0;
	}
}

void update_hazards(void)
{
	if (!stages[selStage].hazard) return;
	for (int v = 0; v < 2; v++) {
		int vx = (v == 0 ? 92 : 164) * FP;
		int ph = (matchTimer % 330) - (v == 0 ? 0 : 165);
		if (ph < 0) ph += 330;
		if (ph >= 46) { hazardHit[v] = 0; continue; }
		int gy = plats[0].y * FP;
		for (int idx = 0; idx < 2; idx++) {
			if (hazardHit[v] & (1 << idx)) continue;
			Fighter *f = &fighters[idx];
			if (!f->active || f->state == ST_DEAD || f->state == ST_OUT || f->invuln > 0) continue;
			if (f->x > vx - 15 * FP && f->x < vx + 15 * FP && f->y > gy - 62 * FP && f->y < gy + 4 * FP) {
				hazardHit[v] |= 1 << idx;
				apply_hit(NULL, -1, f, idx, f->x < vx ? -1 : 1, 10, 30, 30, 2, 10, 3, 2);
			}
		}
	}
}

void check_ko(int idx)
{
	Fighter *f = &fighters[idx];
	if (!f->active || f->state == ST_DEAD || f->state == ST_OUT) return;
	if (f->x < BLAST_L * FP || f->x > BLAST_R * FP || f->y < BLAST_T * FP || f->y > BLAST_B * FP) {
		int kx = clamp(f->x >> 4, 14, SW - 14);
		int ky = clamp(f->y >> 4, 14, SH - 14);
		ko_blast(kx, ky, chars[f->cid].cAccent);
		sfxPlay(SFX_KO);
		shake = 12;
		f->stocks--;
		kos[1 - idx]++;
		f->damage = 0;
		f->vx = f->vy = 0;
		f->hitlag = 0;
		f->lag = 0;
		f->moveHit = 0;
		if (f->stocks <= 0) {
			f->stocks = 0;
			f->state = ST_OUT;
			f->active = 0;
			matchOver = 1;
			winnerIdx = 1 - idx;
			matchOverTimer = 95;
		} else {
			f->state = ST_DEAD;
			f->stTimer = 70;
		}
	}
}

