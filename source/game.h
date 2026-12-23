#ifndef GAME_H
#define GAME_H

#include <nds.h>
#include "gfx.h"
#include "chars.h"
#include "audio.h"

#define SW 256
#define SH 192
#define FP 16

/* blast zones (pixels) */
#define BLAST_L (-56)
#define BLAST_R 312
#define BLAST_T (-96)
#define BLAST_B 248

/* game states */
enum { GS_TITLE = 0, GS_CHARSEL, GS_STAGESEL, GS_DIFF, GS_MATCH, GS_RESULTS };

/* fighter states */
enum { ST_IDLE = 0, ST_ATTACK, ST_SPECIAL, ST_HITSTUN, ST_SHIELD, ST_DODGE, ST_STUN, ST_DEAD, ST_OUT };

/* moves */
enum { MV_NORMAL = 0, MV_SIDE, MV_UP, MV_AIR, MV_SPECIAL };

/* fx types */
enum { FX_DOT = 0, FX_STAR, FX_RING, FX_KO };

#define MAX_FX 48
#define MAX_PROJ 4
#define NUM_PLATS 5
#define NUM_STAGES 4

typedef struct {
	const char *name, *sub, *desc;
	int hazard;
	int mainX0, mainX1, mainY;
	int nPlat;
	struct { int x, y, w, axis, range, speed; } pdef[3];
	u16 skyTop, skyBot, accent, platTop, platBody, platEdge;
} StageDef;

typedef struct {
	int x, y, w;
	int baseX, baseY, axis, range, phase, speed;
	int dx, dy;
} Plat;

typedef struct {
	int dur, hit, reach, dmg, kbBase, kbGrow, kx, ky; /* kx, ky in tenths */
} AtkDef;

typedef struct {
	int active;    /* 1 while in the match */
	int cid;
	int isCPU;
	int facing;
	int x, y, vx, vy;   /* FP */
	int onGround;       /* -1 air, 0 main, 1.. plat index */
	int jumpsLeft, airdodged, airSpecialUsed;
	int damage;
	int stocks;
	int state, stTimer;
	int move;           /* current move / special phase */
	int moveHit;        /* single hit flag or multi-hit cooldown */
	int hitlag, invuln, flash, lag, dropTimer, spCooldown, shieldHP;
	int animT;
	/* AI */
	int aiTimer, aiMx, aiAtkReq, aiJumpReq, aiShieldTimer, aiAtkCooldown, aiRecoverUsed;
} Fighter;

typedef struct { int active, owner, x, y, vx, life, dmg, kbBase, kbGrow, spin; } Proj;
typedef struct { int active, x, y, vx, vy, life, maxLife, type, size; u16 col; } Fx;

extern const StageDef stages[NUM_STAGES];
extern Plat plats[NUM_PLATS];
extern int platCount;
extern const AtkDef atk_def[NUM_CHARS][4];

extern Fighter fighters[2];
extern Proj projs[MAX_PROJ];
extern Fx fxs[MAX_FX];
extern int hazardHit[2];

extern int frameCount;
extern int matchTimer, matchOver, winnerIdx, shake;
extern int kos[2], dmgDealt[2];
extern int paused, pauseSel;
extern int selChar, cpuChar, selStage, selDiff, selStocks;
extern int gameState;

/* touch input flags, updated by main.c every frame */
extern int tDir, tEdgeA, tEdgeB, tEdgeJump, tEdgeX, tHeldX;
extern int tHeldA, tHeldB, tHeldJump;

/* main.c services */
int rnd(void);
int irnd(int n);
int clamp(int v, int lo, int hi);
int iabs(int v);
int sign(int v);

/* stages.c */
void stage_select(int idx);
void stage_update(void);
void draw_stage_bg(u16 *fb, int idx, int tick);
void stage_bg_prepare(int idx);
void draw_stage_plats(u16 *fb, int idx, int tick);
void draw_stage_preview(u16 *fb, int idx, int x, int y, int w, int h, int tick);

/* match.c */
void match_init(void);
void match_update(void);
void draw_fighters(u16 *fb);
void draw_projectiles(u16 *fb);
void draw_fx(u16 *fb);
const char *ai_level_name(int lv);
int ai_stat(int which, int lv);

/* draw.c */
void draw_title_top(u16 *fb, int tick);
void draw_title_sub(u16 *fb);
void draw_charselect_top(u16 *fb, int tick);
void draw_charselect_sub(u16 *fb);
void draw_stageselect_top(u16 *fb, int tick);
void draw_stageselect_sub(u16 *fb);
void draw_diff_top(u16 *fb, int tick);
void draw_diff_sub(u16 *fb);
void draw_match_top(u16 *fb);
void draw_match_sub(u16 *fb, int tick);
void draw_pause_top(u16 *fb);
void draw_pause_sub(u16 *fb);
void draw_results_top(u16 *fb, int tick);
void draw_results_sub(u16 *fb);

#endif
