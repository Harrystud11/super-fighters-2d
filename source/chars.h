#ifndef CHARS_H
#define CHARS_H

#include <nds.h>

#define NUM_CHARS 4

enum { CH_KAI = 0, CH_ZIP = 1, CH_RAZE = 2, CH_NOVA = 3 };

enum { POSE_IDLE = 0, POSE_RUN, POSE_JUMP, POSE_ATTACK, POSE_SPECIAL, POSE_HURT };

enum { SP_DASH = 0, SP_SPIN, SP_SLAM, SP_BEAM };

typedef struct {
	const char *name;
	const char *role;
	const char *specialName;
	const char *bio;
	int barSpeed, barPower, barWeight; /* 1..10, shown on the select screen */

	/* physics, fixed point: 16 = 1 pixel */
	int walk;      /* run speed on ground */
	int airSpeed;  /* max horizontal speed in air */
	int jumpV;     /* first jump velocity */
	int djumpV;    /* double (recovery) jump velocity */
	int gravity;   /* downward acceleration per frame */
	int maxFall;   /* terminal fall speed */
	int weight;    /* knockback divisor, 100 = normal */
	int special;   /* SP_* */
	int proj;      /* 1 if the special shoots a projectile */

	/* look */
	int bodyW, bodyH;
	u16 cShirt, cShirtD, cPants, cSkin, cHair, cAccent, cBoot, cEye;
} CharDef;

extern const CharDef chars[NUM_CHARS];

/* Draw a fighter with feet at (cx, gy). pose is POSE_*, t is an animation timer. */
void drawFighter(u16 *fb, int id, int cx, int gy, int facing, int pose, int t, int flash);

/* Draw a 32x32 character portrait inside the box at (x, y). */
void drawPortrait(u16 *fb, int id, int x, int y);

#endif
