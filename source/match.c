#include "match_internal.h"

/* dur, hit frame, reach, damage, base kb, kb growth, dir x, dir y (tenths) */
const AtkDef atk_def[NUM_CHARS][4] = {
	/* KAI */
	{ {16, 5, 26, 6, 16, 14, 10, 2}, {30, 10, 32, 13, 28, 42, 10, 3},
	  {24, 7, 30, 10, 24, 34, 2, 10}, {18, 5, 26, 8, 20, 22, 8, 3} },
	/* ZIP */
	{ {11, 3, 22, 4, 12, 10, 10, 2}, {24, 8, 26, 9, 22, 34, 10, 3},
	  {20, 6, 26, 7, 20, 28, 2, 10}, {14, 4, 22, 6, 16, 16, 8, 3} },
	/* RAZE */
	{ {22, 8, 30, 9, 20, 20, 10, 2}, {40, 14, 36, 18, 34, 50, 10, 4},
	  {30, 10, 32, 13, 28, 38, 2, 10}, {22, 7, 30, 11, 24, 28, 8, 3} },
	/* NOVA */
	{ {16, 5, 28, 5, 14, 12, 10, 2}, {30, 10, 36, 11, 26, 38, 10, 3},
	  {24, 7, 30, 9, 22, 30, 2, 10}, {18, 5, 28, 7, 18, 20, 8, 3} },
};

/* AI tuning per CPU level 1..10 */
const int AI_TICK[11]  = {0, 26, 22, 19, 16, 13, 11, 9, 7, 6, 5};
const int AI_AGGR[11]  = {0, 22, 28, 36, 45, 54, 64, 74, 84, 93, 100};
const int AI_DODGE[11] = {0, 4, 8, 14, 22, 30, 40, 50, 62, 74, 86};
const int AI_RECOV[11] = {0, 18, 28, 40, 52, 64, 75, 85, 93, 97, 100};
const int AI_DI[11]    = {0, 0, 0, 8, 16, 26, 38, 52, 68, 85, 96};
const int AI_SPEED[11] = {0, 55, 64, 73, 82, 89, 95, 100, 100, 100, 100};

Fighter fighters[2];
Proj projs[MAX_PROJ];
Fx fxs[MAX_FX];
int hazardHit[2];
int matchOverTimer;


/* ------------------------------------------------------------- fx helpers -- */

void spawn_fx(int x, int y, int vx, int vy, int life, int type, int size, u16 col)
{
	for (int i = 0; i < MAX_FX; i++) {
		if (!fxs[i].active) {
			Fx *p = &fxs[i];
			p->active = 1;
			p->x = x; p->y = y; p->vx = vx; p->vy = vy;
			p->life = life; p->maxLife = life;
			p->type = type; p->size = size; p->col = col;
			return;
		}
	}
}

void hit_sparks(int x, int y, int power, u16 col)
{
	u16 c1 = power >= 2 ? C(255, 210, 90) : (power == 1 ? C(255, 240, 150) : C(255, 255, 255));
	u16 c2 = C(255, 255, 255);
	int n = 4 + power * 2;
	for (int i = 0; i < n; i++)
		spawn_fx(x, y, irnd(13) - 6, irnd(11) - 7, 8 + irnd(9), FX_DOT, 2 + (i & 1), (i & 1) ? col : c1);
	spawn_fx(x, y, 0, 0, 5 + power * 2, FX_STAR, 9 + power * 5, c1);
	spawn_fx(x, y, 0, 0, 7 + power * 2, FX_STAR, 6 + power * 3, c2);
}

void ring_fx(int x, int y, u16 col, int size)
{
	spawn_fx(x, y, 0, 0, 12, FX_RING, size, col);
}

void ko_blast(int x, int y, u16 col)
{
	spawn_fx(x, y, 0, 0, 26, FX_RING, 34, col);
	spawn_fx(x, y, 0, 0, 18, FX_RING, 22, C(255, 255, 255));
	spawn_fx(x, y, 0, 0, 14, FX_STAR, 24, C(255, 240, 140));
	for (int i = 0; i < 12; i++)
		spawn_fx(x, y, irnd(15) - 7, irnd(15) - 7, 14 + irnd(14), FX_DOT, 3, (i & 1) ? col : C(255, 230, 120));
}

/* --------------------------------------------------------------- attacks --- */

void apply_hit(Fighter *att, int attIdx, Fighter *def, int defIdx, int dirSign,
                      int dmg, int kbBase, int kbGrow, int kx, int ky, int hitlag, int fxPow)
{
	if (!def->active || def->state == ST_DEAD || def->state == ST_OUT) return;
	if (def->invuln > 0) return;
	if (def->state == ST_DODGE && def->stTimer > 2) return;

	int px = def->x >> 4, py = (def->y >> 4) - chars[def->cid].bodyH / 2;
	u16 col = chars[def->cid].cAccent;

	if (def->state == ST_SHIELD) {
		def->shieldHP -= dmg * 24;
		if (def->shieldHP <= 0) {
			def->shieldHP = 0;
			def->state = ST_STUN;
			def->stTimer = 90;
			def->vx = dirSign * 40;
			def->vy = -60;
			def->onGround = -1;
			sfxPlay(SFX_BREAK);
			hit_sparks(px, py, 2, C(120, 220, 255));
		} else {
			def->vx = dirSign * 30;
			sfxPlay(SFX_SHIELD);
			spawn_fx(px - dirSign * 12, py, 0, 0, 8, FX_STAR, 10, C(140, 230, 255));
		}
		if (att) att->vx = -dirSign * 34;
		return;
	}

	def->damage += dmg;
	if (def->damage > 999) def->damage = 999;

	int kb10 = kbBase + def->damage * kbGrow / 100;
	if (def->isCPU && irnd(100) < AI_DI[selDiff]) kb10 = kb10 * 86 / 100;
	kb10 = kb10 * 100 / chars[def->cid].weight;
	if (kb10 < 8) kb10 = 8;

	def->vx = dirSign * (kb10 * kx * FP) / 100;
	def->vy = -(kb10 * ky * FP) / 100;
	if (def->vy > -FP) def->vy = -FP;

	def->state = ST_HITSTUN;
	def->stTimer = 5 + kb10 * 3 / 5;
	def->onGround = -1;
	def->jumpsLeft = 1;
	def->airdodged = 0;
	def->airSpecialUsed = 0;
	def->lag = 0;
	def->moveHit = 0;
	def->flash = 4;
	def->aiShieldTimer = 0;
	def->aiAtkReq = -1;
	def->aiJumpReq = 0;
	def->aiTimer = 4;
	def->aiRecoverUsed = 0;

	if (att) { att->hitlag = hitlag; def->hitlag = hitlag; }
	else def->hitlag = hitlag > 2 ? 2 : hitlag;

	int cx = (def->x >> 4) - dirSign * 4;
	hit_sparks(cx, py, fxPow, col);
	sfxPlay(fxPow >= 2 ? SFX_HIT3 : (fxPow == 1 ? SFX_HIT2 : SFX_HIT1));
	if (fxPow >= 1) shake = fxPow >= 2 ? 7 : 4;
	if (attIdx >= 0) dmgDealt[attIdx] += dmg;
}

void start_attack(Fighter *f, int mv)
{
	const AtkDef *a = &atk_def[f->cid][mv];
	f->state = ST_ATTACK;
	f->move = mv;
	f->stTimer = a->dur;
	f->moveHit = 0;
	f->lag = 0;
	if (f->onGround >= 0) f->vx = (mv == MV_SIDE) ? f->facing * 30 : 0;
}

void fire_projectile(int idx)
{
	Fighter *f = &fighters[idx];
	for (int i = 0; i < MAX_PROJ; i++) {
		if (projs[i].active) continue;
		Proj *p = &projs[i];
		p->active = 1;
		p->owner = idx;
		p->x = f->x + f->facing * 18 * FP;
		p->y = f->y - 19 * FP;
		p->vx = f->facing * 92;
		p->life = 110;
		p->dmg = 10;
		p->kbBase = 24;
		p->kbGrow = 34;
		p->spin = 0;
		ring_fx(p->x >> 4, p->y >> 4, C(140, 250, 255), 12);
		sfxPlay(SFX_PROJ);
		return;
	}
}

void start_special(Fighter *f, int idx)
{
	const CharDef *d = &chars[f->cid];
	f->state = ST_SPECIAL;
	f->move = 0;
	f->moveHit = 0;
	f->lag = 0;
	if (f->onGround < 0) f->airSpecialUsed = 1;
	switch (d->special) {
	case SP_DASH:
		f->stTimer = 15;
		f->vx = f->facing * 104;
		f->vy = 0;
		sfxPlay(SFX_SPECIAL);
		break;
	case SP_SPIN:
		f->stTimer = 20;
		f->vx = f->facing * 84;
		if (f->onGround < 0) { f->vy = -58; f->onGround = -1; }
		sfxPlay(SFX_SPECIAL);
		break;
	case SP_SLAM:
		if (f->onGround >= 0) {
			f->stTimer = 12;
			f->vy = -88;
			f->vx = f->facing * 28;
			f->onGround = -1;
			f->move = 0;
		} else {
			f->move = 1;
			f->vx = f->facing * 10;
			f->vy = 150;
			f->stTimer = 60;
		}
		sfxPlay(SFX_SPECIAL);
		break;
	case SP_BEAM:
		f->stTimer = 22;
		f->vx = 0;
		sfxPlay(SFX_SPECIAL);
		break;
	}
	ring_fx(f->x >> 4, (f->y >> 4) - 14, d->cAccent, 18);
}

void slam_quake(int idx)
{
	Fighter *att = &fighters[idx];
	int gy = (att->y >> 4);
	int gx = att->x >> 4;
	int gyPix = plats[att->onGround >= 0 ? att->onGround : 0].y;
	(void)gy;
	shake = 9;
	sfxPlay(SFX_HIT3);
	for (int s = -1; s <= 1; s += 2) {
		for (int k = 0; k < 5; k++)
			spawn_fx(gx + s * (10 + k * 6), gyPix - 2, s * (2 + irnd(3)), -1 - irnd(3), 12 + irnd(8), FX_DOT, 3, C(255, 170, 70));
		spawn_fx(gx + s * 26, gyPix - 4, 0, 0, 10, FX_STAR, 12, C(255, 220, 130));
	}
	spawn_fx(gx, gyPix - 3, 0, 0, 14, FX_RING, 36, C(255, 190, 100));

	Fighter *def = &fighters[1 - idx];
	if (!def->active || def->state == ST_DEAD || def->state == ST_OUT) return;
	int dxp = (def->x >> 4) - gx;
	int dyp = (def->y >> 4) - gyPix;
	if (dyp > 44 || dyp < -26) return;
	for (int s = -1; s <= 1; s += 2) {
		if (s * dxp < -20 || s * dxp > 48) continue;
		apply_hit(att, idx, def, 1 - idx, s, 14, 26, 34, 5, 9, 4, 2);
		break;
	}
}


/* -------------------------------------------------------------- match api -- */

void match_init(void)
{
	stage_select(selStage);
	stage_bg_prepare(selStage);
	int mw = plats[0].w;
	for (int i = 0; i < 2; i++) {
		Fighter *f = &fighters[i];
		f->active = 1;
		f->cid = i == 0 ? selChar : cpuChar;
		f->isCPU = i == 1;
		f->facing = i == 0 ? 1 : -1;
		(void)mw;
		f->x = (i == 0 ? plats[0].x + 22 : plats[0].x + plats[0].w - 22) * FP;
		f->y = plats[0].y * FP;
		f->vx = f->vy = 0;
		f->onGround = 0;
		f->jumpsLeft = 1;
		f->airdodged = 0;
		f->airSpecialUsed = 0;
		f->damage = 0;
		f->stocks = selStocks;
		f->state = ST_IDLE;
		f->stTimer = 0;
		f->move = 0;
		f->moveHit = 0;
		f->hitlag = 0;
		f->invuln = 0;
		f->flash = 0;
		f->lag = 0;
		f->dropTimer = 0;
		f->spCooldown = 0;
		f->shieldHP = 1000;
		f->animT = i * 7;
		f->aiTimer = 20 + i * 13;
		f->aiMx = 0;
		f->aiAtkReq = -1;
		f->aiJumpReq = 0;
		f->aiShieldTimer = 0;
		f->aiAtkCooldown = 30;
		f->aiRecoverUsed = 0;
	}
	for (int i = 0; i < MAX_PROJ; i++) projs[i].active = 0;
	for (int i = 0; i < MAX_FX; i++) fxs[i].active = 0;
	hazardHit[0] = hazardHit[1] = 0;
	matchTimer = 0;
	matchOver = 0;
	matchOverTimer = 0;
	winnerIdx = -1;
	shake = 0;
	kos[0] = kos[1] = 0;
	dmgDealt[0] = dmgDealt[1] = 0;
	paused = 0;
	pauseSel = 0;
}

void match_update(void)
{
	stage_update();
	In in0, in1;
	memset(&in0, 0, sizeof in0);
	memset(&in1, 0, sizeof in1);
	in0.atkMove = -1;
	in1.atkMove = -1;
	if (fighters[0].active) human_input(&in0, &fighters[0]);
	if (fighters[1].active) ai_input(&in1, &fighters[1], 1, &fighters[0], selDiff);
	update_fighter(0, &in0);
	update_fighter(1, &in1);
	check_attacks(0);
	check_attacks(1);
	update_projectiles();
	update_hazards();

	for (int i = 0; i < MAX_FX; i++) {
		Fx *p = &fxs[i];
		if (!p->active) continue;
		p->x += p->vx;
		p->y += p->vy;
		if (p->type == FX_DOT) p->vy++;
		if (--p->life <= 0) p->active = 0;
	}

	check_ko(0);
	check_ko(1);
	if (shake > 0) shake--;
	if (matchOver) {
		if (--matchOverTimer <= 0) gameState = GS_RESULTS;
	} else {
		matchTimer++;
	}
}

