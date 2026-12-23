#include "match_internal.h"

/* ---------------------------------------------------------------- physics -- */

void do_jump(Fighter *f, int dbl)
{
	const CharDef *d = &chars[f->cid];
	if (dbl) {
		f->vy = -d->djumpV;
		f->jumpsLeft--;
		sfxPlay(SFX_DJUMP);
		ring_fx(f->x >> 4, f->y >> 4, d->cAccent, 16);
	} else {
		f->vy = -d->jumpV;
		f->onGround = -1;
		f->y -= 2 * FP;
		sfxPlay(SFX_JUMP);
	}
	f->dropTimer = 0;
}

void start_shield(Fighter *f)
{
	f->state = ST_SHIELD;
	f->vx = 0;
}

void start_roll(Fighter *f, int dir)
{
	f->state = ST_DODGE;
	f->stTimer = 18;
	f->vx = dir * 76;
	f->facing = dir;
	sfxPlay(SFX_SHIELD);
}

void start_airdodge(Fighter *f, int mx)
{
	f->state = ST_DODGE;
	f->stTimer = 16;
	f->airdodged = 1;
	f->vx = mx * 70;
	f->vy = 0;
	sfxPlay(SFX_SHIELD);
}

int overlap(int ax0, int ay0, int ax1, int ay1, int bx0, int by0, int bx1, int by1)
{
	return ax0 < bx1 && ax1 > bx0 && ay0 < by1 && ay1 > by0;
}

void attack_box(const Fighter *f, const AtkDef *a, int *x0, int *y0, int *x1, int *y1)
{
	int cx = f->x >> 4, gy = f->y >> 4;
	int bh = chars[f->cid].bodyH;
	if (f->move == MV_UP) {
		*x0 = cx - a->reach / 2 - 6;
		*x1 = cx + a->reach / 2 + 6;
		*y0 = gy - bh - a->reach - 10;
		*y1 = gy - bh + 8;
	} else if (f->move == MV_AIR) {
		if (f->facing > 0) { *x0 = cx + 2; *x1 = cx + a->reach + 4; }
		else { *x0 = cx - a->reach - 4; *x1 = cx - 2; }
		*y0 = gy - bh - 2;
		*y1 = gy + 3;
	} else {
		if (f->facing > 0) { *x0 = cx + 4; *x1 = cx + a->reach + 2; }
		else { *x0 = cx - a->reach - 2; *x1 = cx - 4; }
		*y0 = gy - bh + 1;
		*y1 = gy - 1;
	}
}

void update_fighter(int idx, In *in)
{
	Fighter *f = &fighters[idx];
	const CharDef *d = &chars[f->cid];
	if (!f->active || f->state == ST_OUT) return;
	if (f->hitlag > 0) { f->hitlag--; return; }

	f->animT++;
	if (f->invuln > 0) f->invuln--;
	if (f->flash > 0) f->flash--;
	if (f->dropTimer > 0) f->dropTimer--;
	if (f->spCooldown > 0) f->spCooldown--;
	if (f->aiAtkCooldown > 0) f->aiAtkCooldown--;
	if (f->state == ST_SPECIAL && d->special == SP_SPIN && f->moveHit > 0) f->moveHit--;
	if (f->shieldHP < 1000 && f->state != ST_SHIELD) f->shieldHP += 5;

	if (f->state == ST_DEAD) {
		if (--f->stTimer <= 0) {
			f->x = 128 * FP;
			f->y = 22 * FP;
			f->vx = f->vy = 0;
			f->state = ST_IDLE;
			f->onGround = -1;
			f->jumpsLeft = 1;
			f->invuln = 100;
			f->damage = 0;
			f->airdodged = 0;
			f->airSpecialUsed = 0;
			f->spCooldown = 0;
			f->shieldHP = 1000;
			f->lag = 0;
			f->hitlag = 0;
			f->moveHit = 0;
			ring_fx(128, 22, d->cAccent, 30);
			sfxPlay(SFX_DJUMP);
		}
		return;
	}

	int act = (f->lag == 0);
	if (f->lag > 0) f->lag--;

	switch (f->state) {
	case ST_IDLE:
		if (f->onGround >= 0) {
			if (!act) { f->vx = f->vx * 5 / 8; break; }
			if (in->mx) { f->facing = in->mx; f->vx = f->facing * d->walk; }
			else f->vx = f->vx * 5 / 8;
			if (in->jump) {
				if (in->downHeld && f->onGround > 0) {
					f->dropTimer = 12;
					f->onGround = -1;
					f->y += FP;
					f->vy = 16;
				} else do_jump(f, 0);
			} else if (in->atk) {
				int mv = in->atkMove >= 0 ? in->atkMove : (in->upHeld ? MV_UP : (in->mx ? MV_SIDE : MV_NORMAL));
				if (mv > MV_UP) mv = MV_NORMAL;
				start_attack(f, mv);
			} else if (in->sp && f->spCooldown == 0) {
				start_special(f, idx);
			} else if (in->xPress) {
				if (in->mx) start_roll(f, in->mx);
				else start_shield(f);
			}
		} else {
			if (act) {
				if (in->mx) {
					f->facing = in->mx;
					f->vx += in->mx * 7;
					if (f->vx > d->airSpeed) f->vx = d->airSpeed;
					if (f->vx < -d->airSpeed) f->vx = -d->airSpeed;
				} else {
					f->vx = f->vx * 31 / 32;
				}
				if (in->jump && f->jumpsLeft > 0) do_jump(f, 1);
				else if (in->atk) start_attack(f, MV_AIR);
				else if (in->sp && f->spCooldown == 0 && !f->airSpecialUsed) start_special(f, idx);
				else if (in->xPress && !f->airdodged) start_airdodge(f, in->mx);
				if (in->downHeld && !in->jump && f->state == ST_IDLE && f->vy > 0 && f->vy < d->maxFall)
					f->vy = d->maxFall;   /* fast fall */
			} else {
				f->vx = f->vx * 31 / 32;
			}
		}
		break;

	case ST_ATTACK: {
		f->stTimer--;
		if (f->onGround >= 0) f->vx = f->vx * 7 / 8;
		else f->vx = f->vx * 63 / 64;
		if (f->stTimer <= 0) { f->state = ST_IDLE; f->moveHit = 0; }
		break;
	}

	case ST_SPECIAL:
		switch (d->special) {
		case SP_DASH:
			f->stTimer--;
			f->vx = f->facing * 104;
			f->vy = 0;
			if ((frameCount & 1) == 0)
				spawn_fx((f->x >> 4) - f->facing * 10, (f->y >> 4) - 14 + irnd(13), 0, 0, 9, FX_DOT, 3, d->cAccent);
			if (f->stTimer <= 0) { f->state = ST_IDLE; f->spCooldown = 22; f->vx = f->facing * 44; }
			break;
		case SP_SPIN:
			f->stTimer--;
			f->vx = f->facing * 84;
			if (f->onGround < 0 && f->vy > 24) f->vy = 24;
			if ((frameCount & 1) == 0)
				spawn_fx((f->x >> 4) + irnd(25) - 12, (f->y >> 4) - 6 - irnd(20), 0, 0, 8, FX_DOT, 3, d->cAccent);
			if (f->stTimer <= 0) {
				f->state = ST_IDLE;
				f->spCooldown = 24;
				if (f->onGround < 0) f->vy = -74;
				else f->vx = f->facing * 30;
			}
			break;
		case SP_SLAM:
			if (f->move == 0) {
				f->stTimer--;
				if (f->stTimer <= 0 || f->vy >= 0) {
					f->move = 1;
					f->vx = f->facing * 12;
					f->vy = 168;
					f->stTimer = 80;
				}
			} else {
				f->vy = 176;
				if (f->stTimer > 0) f->stTimer--;
				if ((frameCount & 1) == 0)
					spawn_fx((f->x >> 4) + irnd(13) - 6, (f->y >> 4) - 26, 0, -2, 8, FX_DOT, 3, C(255, 190, 100));
			}
			break;
		case SP_BEAM:
			f->stTimer--;
			f->vx = f->vx * 3 / 4;
			if (f->stTimer == 12 && f->moveHit == 0) { fire_projectile(idx); f->moveHit = 1; }
			if (f->stTimer <= 0) { f->state = ST_IDLE; f->spCooldown = 26; }
			break;
		}
		break;

	case ST_HITSTUN:
		f->stTimer--;
		if (f->onGround >= 0) {
			f->vx = f->vx * 14 / 16;
		} else {
			if (f->vx > 0) { f->vx -= 1; if (f->vx < 0) f->vx = 0; }
			else if (f->vx < 0) { f->vx += 1; if (f->vx > 0) f->vx = 0; }
		}
		if (f->stTimer <= 0) { f->state = ST_IDLE; f->jumpsLeft = 1; f->airdodged = 0; }
		break;

	case ST_SHIELD:
		f->vx = f->vx * 5 / 8;
		f->shieldHP -= 3;
		if (f->shieldHP <= 0) { f->shieldHP = 100; f->state = ST_IDLE; f->lag = 8; }
		else if (in->jump && f->onGround >= 0) { f->state = ST_IDLE; do_jump(f, 0); }
		else if (in->sp && f->spCooldown == 0 && f->onGround >= 0) { f->state = ST_IDLE; start_special(f, idx); }
		else if (!in->xHeld) f->state = ST_IDLE;
		break;

	case ST_DODGE:
		f->stTimer--;
		f->vx = f->vx * 7 / 8;
		if (f->stTimer <= 0) { f->state = ST_IDLE; f->vy = 0; }
		break;

	case ST_STUN:
		f->stTimer--;
		if (f->onGround >= 0) f->vx = f->vx * 7 / 8;
		if (f->stTimer <= 0) { f->state = ST_IDLE; f->shieldHP = 1000; }
		break;
	}

	/* gravity */
	int noGrav = (f->state == ST_DODGE) || (f->state == ST_SPECIAL && d->special == SP_DASH);
	if (f->onGround < 0 && !noGrav) {
		f->vy += d->gravity;
		int cap = d->maxFall;
		if (f->state == ST_HITSTUN) cap = 180;
		if (f->vy > cap && !(f->state == ST_SPECIAL && d->special == SP_SLAM && f->move == 1)) f->vy = cap;
	}

	/* integrate */
	int wasAir = f->onGround < 0;
	int prevFeet = f->y;
	int prevHead = f->y - d->bodyH * FP;
	int prevX = f->x;
	if (f->onGround > 0) {
		Plat *p = &plats[f->onGround];
		f->x += p->dx * FP;
		f->y = p->y * FP;
		prevFeet = f->y;
	}
	f->x += f->vx;
	f->y += f->vy;

	/* walked or slid off the edge of the platform: start to fall */
	if (f->onGround >= 0) {
		Plat *p = &plats[f->onGround];
		if (f->x < (p->x - 7) * FP || f->x > (p->x + p->w + 7) * FP) f->onGround = -1;
	}

	/* landing on a platform */
	if (f->onGround < 0 && f->vy >= 0 && wasAir) {
		for (int i = 0; i < platCount; i++) {
			Plat *p = &plats[i];
			int top = p->y * FP;
			if (f->x < (p->x - 7) * FP || f->x > (p->x + p->w + 7) * FP) continue;
			if (i > 0 && f->dropTimer > 0) continue;
			if (prevFeet <= top + FP && f->y >= top) {
				f->onGround = i;
				f->y = top;
				f->vy = 0;
				f->jumpsLeft = 1;
				f->airdodged = 0;
				f->airSpecialUsed = 0;
				f->aiRecoverUsed = 0;
				if (f->state == ST_SPECIAL && d->special == SP_SLAM && f->move == 1) {
					slam_quake(idx);
					f->state = ST_IDLE;
					f->lag = 14;
					f->spCooldown = 32;
					f->moveHit = 0;
				} else if (f->state == ST_SPECIAL) {
					f->state = ST_IDLE;
					f->spCooldown = 20;
					sfxPlay(SFX_LAND);
				} else if (f->state == ST_ATTACK) {
					f->state = ST_IDLE;
					f->lag = 7;
					sfxPlay(SFX_LAND);
				} else if (f->state == ST_DODGE) {
					f->state = ST_IDLE;
				} else {
					if (f->state == ST_HITSTUN && f->stTimer > 12) f->stTimer = 12;
					if (f->vx > 24 || f->vx < -24) {
						for (int k = 0; k < 3; k++)
							spawn_fx((f->x >> 4) + irnd(13) - 6, (f->y >> 4) - 1, irnd(5) - 2, -1 - irnd(2), 8, FX_DOT, 2, C(230, 230, 230));
					}
					sfxPlay(SFX_LAND);
				}
				f->moveHit = 0;
				break;
			}
		}
	}

	/* main stage is solid from the sides and below */
	if (f->onGround != 0 && f->state != ST_DEAD) {
		int mTop = plats[0].y * FP, mBot = (plats[0].y + 14) * FP;
		int mx0 = plats[0].x * FP, mx1 = (plats[0].x + plats[0].w) * FP;
		int hw = 7 * FP, bh = d->bodyH * FP;
		if (f->x + hw > mx0 && f->x - hw < mx1) {
			int feet = f->y, head = f->y - bh;
			if (feet > mTop + 4 * FP && head < mBot) {
				if (prevHead >= mBot - 4 * FP && f->vy < 0) {
					f->y = mBot + bh + FP;
					f->vy = 0;
				} else {
					int mid = (mx0 + mx1) / 2;
					if (f->x < mid) {
						f->x = mx0 - hw;
						if (f->vx > 0) f->vx = (f->state == ST_HITSTUN) ? -f->vx / 2 : 0;
					} else {
						f->x = mx1 + hw;
						if (f->vx < 0) f->vx = (f->state == ST_HITSTUN) ? -f->vx / 2 : 0;
					}
				}
			}
		}
	}
	(void)prevX;
}

