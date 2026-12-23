#ifndef MATCH_INTERNAL_H
#define MATCH_INTERNAL_H

#include "game.h"

/* One frame of input for a fighter (buttons or AI). */
typedef struct {
	int mx, jump, atk, atkMove, sp, xPress, xHeld, upHeld, downHeld;
} In;

/* AI tuning per CPU level 1..10 (defined in match.c) */
extern const int AI_TICK[11];
extern const int AI_AGGR[11];
extern const int AI_DODGE[11];
extern const int AI_RECOV[11];
extern const int AI_DI[11];
extern const int AI_SPEED[11];
extern int matchOverTimer;

/* match.c: effects, hit application, attack and special actions */
void spawn_fx(int x, int y, int vx, int vy, int life, int type, int size, u16 col);
void hit_sparks(int x, int y, int power, u16 col);
void ring_fx(int x, int y, u16 col, int size);
void ko_blast(int x, int y, u16 col);
void apply_hit(Fighter *att, int attIdx, Fighter *def, int defIdx, int dirSign,
               int dmg, int kbBase, int kbGrow, int kx, int ky, int hitlag, int fxPow);
void start_attack(Fighter *f, int mv);
void fire_projectile(int idx);
void start_special(Fighter *f, int idx);
void slam_quake(int idx);

/* match_move.c: jumping, defence, hit boxes and fighter simulation */
void do_jump(Fighter *f, int dbl);
void start_shield(Fighter *f);
void start_roll(Fighter *f, int dir);
void start_airdodge(Fighter *f, int mx);
int overlap(int ax0, int ay0, int ax1, int ay1, int bx0, int by0, int bx1, int by1);
void attack_box(const Fighter *f, const AtkDef *a, int *x0, int *y0, int *x1, int *y1);
void update_fighter(int idx, In *in);

/* match_hit.c: hit checks, projectiles, hazards and blast zones */
void check_attacks(int ai);
void update_projectiles(void);
void update_hazards(void);
void check_ko(int idx);

/* match_ai.c: CPU opponent and player input */
void ai_input(In *in, Fighter *f, int idx, Fighter *o, int lv);
void human_input(In *in, Fighter *f);

#endif
