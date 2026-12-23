#include "match_internal.h"

const char *ai_level_name(int lv)
{
	static const char *names[11] = { "", "ROOKIE", "BEGINNER", "NOVICE", "AMATEUR", "REGULAR",
		"SKILLED", "TOUGH", "EXPERT", "ELITE", "MASTER" };
	if (lv < 1) lv = 1;
	if (lv > 10) lv = 10;
	return names[lv];
}

/* 1..10 rating of one AI skill for the difficulty screen */
int ai_stat(int which, int lv)
{
	int v;
	if (lv < 1) lv = 1;
	if (lv > 10) lv = 10;
	switch (which) {
	case 0: v = (30 - AI_TICK[lv]) * 10 / 25; break;
	case 1: v = (AI_AGGR[lv] + 5) / 10; break;
	case 2: v = (AI_DODGE[lv] + 5) / 10; break;
	case 3: v = (AI_RECOV[lv] + 5) / 10; break;
	case 4: v = (AI_DI[lv] + 5) / 10; break;
	default: v = (AI_SPEED[lv] + 5) / 10; break;
	}
	if (v < 1) v = 1;
	if (v > 10) v = 10;
	return v;
}


/* ------------------------------------------------------------------- AI ---- */

void ai_input(In *in, Fighter *f, int idx, Fighter *o, int lv)
{
	int dx = o->x - f->x;
	int adx = dx < 0 ? -dx : dx;
	int dy = o->y - f->y;
	int dir = dx >= 0 ? 1 : -1;
	int grounded = f->onGround >= 0;
	int mx0 = plats[0].x, mx1 = plats[0].x + plats[0].w;

	/* 1) off-stage: recover toward the stage */
	if (!grounded && (f->x < mx0 * FP || f->x > mx1 * FP || f->y > (plats[0].y + 2) * FP)) {
		in->mx = f->x < (SW / 2) * FP ? 1 : -1;
		if (f->y > (plats[0].y - 8) * FP) {
			if (f->jumpsLeft > 0 && !f->aiRecoverUsed) {
				f->aiRecoverUsed = 1;
				if (irnd(100) < AI_RECOV[lv]) in->jump = 1;
			}
			if ((f->cid == CH_KAI || f->cid == CH_ZIP) && f->spCooldown == 0 && !f->airSpecialUsed && lv >= 5) {
				if (irnd(100) < AI_RECOV[lv]) in->sp = 1;
			}
		} else if (f->vy > 20 && f->jumpsLeft > 0) {
			if (irnd(100) < AI_RECOV[lv]) in->jump = 1;
		}
		return;
	}

	/* 2) periodic decisions */
	if (f->aiTimer > 0) {
		f->aiTimer--;
	} else {
		f->aiTimer = AI_TICK[lv] + irnd(4);
		f->aiMx = 0;
		int threat = 0;
		if ((o->state == ST_ATTACK || o->state == ST_SPECIAL) && adx < 56 * FP && dy > -60 * FP && dy < 40 * FP) threat = 1;
		for (int i = 0; i < MAX_PROJ; i++) {
			Proj *p = &projs[i];
			if (p->active && p->owner != idx && iabs(p->x - f->x) < 76 * FP && iabs(p->y - (f->y - 16 * FP)) < 28 * FP)
				threat = 2;
		}
		if (threat && irnd(100) < AI_DODGE[lv]) {
			if (threat == 2 && irnd(100) < 40 + lv * 4) f->aiJumpReq = 1;
			else f->aiShieldTimer = 10 + lv + irnd(6);
		}

		int range = 26 * FP;
		if (!grounded) {
			f->aiMx = dir;
		} else if (adx > range) {
			if (irnd(100) < AI_SPEED[lv]) f->aiMx = dir;
			if (irnd(100) < 4 + lv) f->aiJumpReq = 1;
		} else if (irnd(100) < AI_AGGR[lv] && f->aiAtkCooldown == 0) {
			int pick = irnd(100);
			int mv;
			if (dy < -22 * FP && pick < 30) mv = MV_UP;
			else if (pick < 62) mv = MV_SIDE;
			else if (pick < 86 || f->spCooldown > 0) mv = MV_NORMAL;
			else mv = MV_SPECIAL;
			/* forward-moving moves (dash, spin, slam) are not safe near an edge */
			if (mv == MV_SPECIAL) {
				int nearEdge = dir < 0 ? (f->x < (mx0 + 44) * FP) : (f->x > (mx1 - 44) * FP);
				if (f->onGround != 0) mv = (f->cid == CH_RAZE) ? MV_SIDE : mv;
				else if (nearEdge) mv = MV_NORMAL;
			}
			if (mv == MV_SIDE && f->onGround == 0) {
				int nearEdge = dir < 0 ? (f->x < (mx0 + 30) * FP) : (f->x > (mx1 - 30) * FP);
				if (nearEdge) mv = MV_NORMAL;
			}
			f->aiAtkReq = mv;
			f->aiAtkCooldown = 12 + irnd(18);
		}
		/* opponent on a platform above: hop up to reach them */
		if (grounded && dy < -26 * FP && irnd(100) < 30 + lv * 5) f->aiJumpReq = 1;
		/* the zoner fires the beam from mid range, then walks in again */
		if (chars[f->cid].proj && grounded && f->spCooldown == 0 && f->aiAtkCooldown == 0 && f->state == ST_IDLE &&
		    adx > 40 * FP && adx < 130 * FP && irnd(100) < 8 + lv * 3) {
			f->aiAtkReq = MV_SPECIAL;
			f->aiMx = 0;
			f->aiAtkCooldown = 26 + irnd(14);
		}
		/* stay on the main stage */
		if (grounded && f->onGround == 0 && f->aiMx != 0) {
			int nx = f->x + f->aiMx * 12 * FP;
			if (nx < (plats[0].x + 6) * FP || nx > (plats[0].x + plats[0].w - 6) * FP) f->aiMx = 0;
		}
		/* step away from the magma vents */
		if (stages[selStage].hazard && grounded && f->onGround == 0 && lv >= 2) {
			int cx = f->x >> 4;
			if (iabs(cx - 92) < 18) f->aiMx = cx < 92 ? -1 : 1;
			else if (iabs(cx - 164) < 18) f->aiMx = cx < 164 ? -1 : 1;
		}
		/* on a floating platform with the opponent below: walk off or hop down */
		if (grounded && f->onGround > 0 && dy > 16 * FP && irnd(100) < 35 + lv * 3) f->aiMx = dir;
	}

	if (f->aiShieldTimer > 0) {
		f->aiShieldTimer--;
		if (grounded && f->state != ST_SHIELD && f->state != ST_DODGE) { in->xPress = 1; in->xHeld = 1; f->aiMx = 0; }
	}

	in->mx = f->aiMx;
	if (f->aiAtkReq >= 0 && (f->state == ST_IDLE || f->state == ST_SHIELD) && f->lag == 0) {
		if (f->aiAtkReq == MV_SPECIAL) {
			in->sp = 1;   /* special, not a normal attack */
		} else {
			in->atk = 1;
			in->atkMove = f->aiAtkReq;
		}
		in->mx = dir;   /* turn toward the opponent before the move */
		f->aiAtkReq = -1;
	}
	if (f->aiJumpReq) { in->jump = 1; f->aiJumpReq = 0; }
}

void human_input(In *in, Fighter *f)
{
	(void)f;
	u32 down = keysDown(), held = keysHeld();
	in->mx = ((held & KEY_RIGHT) ? 1 : 0) - ((held & KEY_LEFT) ? 1 : 0);
	in->jump = (down & (KEY_L | KEY_R)) != 0;
	in->atk = (down & KEY_A) != 0;
	in->atkMove = -1;
	in->sp = (down & KEY_B) != 0;
	in->xPress = (down & KEY_X) != 0;
	in->xHeld = (held & KEY_X) != 0;
	in->upHeld = (held & KEY_UP) != 0;
	in->downHeld = (held & KEY_DOWN) != 0;
	if (tDir & 1) in->mx = -1;
	if (tDir & 2) in->mx = 1;
	if (tEdgeJump) in->jump = 1;
	if (tEdgeA) in->atk = 1;
	if (tEdgeB) in->sp = 1;
	if (tEdgeX) in->xPress = 1;
	if (tHeldX) in->xHeld = 1;
}

