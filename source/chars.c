#include "chars.h"
#include "gfx.h"

/* Fixed point: 1 pixel = 16 units. */
const CharDef chars[NUM_CHARS] = {
	/* KAI - balanced all-rounder */
	{
		"KAI", "ALL-ROUNDER", "COMET DASH",
		"Quick, balanced and easy to learn.",
		6, 6, 5,
		38, 35, 116, 104, 7, 128, 100, SP_DASH, 0,
		16, 28,
		C(44, 112, 238), C(26, 70, 170), C(34, 42, 84), C(250, 200, 158),
		C(24, 24, 40), C(236, 58, 62), C(70, 72, 90), C(20, 20, 30)
	},
	/* ZIP - fast and light */
	{
		"ZIP", "SPEEDSTER", "CYCLONE SPIN",
		"Fast and tiny, but flies far when hit.",
		10, 4, 2,
		54, 46, 124, 112, 8, 136, 78, SP_SPIN, 0,
		13, 25,
		C(255, 186, 36), C(220, 132, 22), C(52, 48, 64), C(255, 214, 176),
		C(120, 66, 32), C(58, 228, 96), C(236, 64, 72), C(24, 30, 44)
	},
	/* RAZE - heavy power house */
	{
		"RAZE", "POWERHOUSE", "QUAKE SLAM",
		"Slow and heavy. Hits like a truck.",
		2, 10, 9,
		27, 27, 126, 112, 10, 150, 128, SP_SLAM, 0,
		22, 33,
		C(156, 62, 212), C(100, 36, 146), C(58, 44, 70), C(224, 164, 116),
		C(40, 30, 36), C(198, 206, 222), C(84, 58, 36), C(22, 16, 24)
	},
	/* NOVA - ranged zoner */
	{
		"NOVA", "ZONER", "STAR BEAM",
		"Floaty zoner with a long-range beam.",
		4, 5, 3,
		34, 34, 114, 122, 6, 112, 86, SP_BEAM, 1,
		15, 29,
		C(36, 196, 188), C(20, 126, 136), C(56, 60, 104), C(246, 208, 178),
		C(232, 236, 248), C(160, 92, 255), C(70, 74, 110), C(24, 26, 40)
	}
};

static const u16 COL_OUTLINE = C(16, 12, 24);
static const u16 COL_WHITE = C(255, 255, 255);

/* Draw a body part. lx is the left edge offset from center, along the facing direction. */
static void part(u16 *fb, int cx, int facing, int lx, int y, int w, int h, u16 c, u16 ol, int flash)
{
	if (w <= 0 || h <= 0) return;
	if (flash) { c = COL_WHITE; ol = COL_WHITE; }
	int x = facing > 0 ? cx + lx : cx - lx - w;
	fbFrame(fb, x, y, w, h, ol);
	if (w > 2 && h > 2) fbRect(fb, x + 1, y + 1, w - 2, h - 2, c);
}

void drawFighter(u16 *fb, int id, int cx, int gy, int facing, int pose, int t, int flash)
{
	const CharDef *d = &chars[id];
	int W = d->bodyW, H = d->bodyH;
	u16 shirt = flash ? COL_WHITE : d->cShirt;
	u16 shirtD = flash ? COL_WHITE : d->cShirtD;
	u16 pants = flash ? COL_WHITE : d->cPants;
	u16 skin = flash ? COL_WHITE : d->cSkin;
	u16 hair = flash ? COL_WHITE : d->cHair;
	u16 accent = flash ? COL_WHITE : d->cAccent;
	u16 boot = flash ? COL_WHITE : d->cBoot;
	u16 eye = flash ? COL_WHITE : d->cEye;
	u16 ol = flash ? COL_WHITE : COL_OUTLINE;

	int legH = H * 34 / 100;
	int torsoH = H * 38 / 100;
	int headH = H - legH - torsoH;
	int tw = W * 74 / 100;
	int legW = W * 30 / 100;
	int armW = W * 26 / 100;
	if (armW < 3) armW = 3;
	if (legW < 3) legW = 3;

	int hipY = gy - legH;
	int topY = hipY - torsoH;
	int headY = topY - headH;
	int headW = W * 66 / 100;
	int hx = -(headW / 2);

	int lean = 0;
	int armFrontFwd = 0;   /* extra forward reach of front arm */
	int legSwing = 0;
	int legLiftA = 0, legLiftB = 0;
	int bob = 0;

	if (pose == POSE_RUN) {
		int ph = (t >> 2) & 3;
		legSwing = (ph < 2) ? (W * 20 / 100 + 1) : -(W * 20 / 100 + 1);
		legLiftA = (ph == 3) ? 2 : 0;
		legLiftB = (ph == 1) ? 2 : 0;
		lean = 1;
		bob = (ph == 1 || ph == 3) ? -1 : 0;
	} else if (pose == POSE_JUMP) {
		legLiftA = 3; legLiftB = 1;
		legSwing = 1;
	} else if (pose == POSE_ATTACK) {
		armFrontFwd = W * 65 / 100;
		lean = 1;
	} else if (pose == POSE_SPECIAL) {
		armFrontFwd = W * 50 / 100;
		lean = -1;
	} else if (pose == POSE_HURT) {
		lean = -2;
		armFrontFwd = -2;
	} else {
		bob = (t >> 4) & 1;
	}

	cx += facing * lean;
	int yoff = bob;

	/* ---- back arm ---- */
	part(fb, cx, facing, -(tw / 2) - armW + 1, topY + 3 + yoff, armW, torsoH - 2,
	     (pose == POSE_HURT) ? shirt : shirtD, ol, flash);

	/* ---- back leg ---- */
	part(fb, cx, facing, -(legW) - 1 - legSwing, hipY - legLiftA, legW, legH + legLiftA, pants, ol, flash);
	part(fb, cx, facing, -(legW) - 1 - legSwing, gy - 3, legW, 3, boot, ol, flash);

	/* ---- torso ---- */
	part(fb, cx, facing, -(tw / 2), topY + yoff, tw, torsoH, shirt, ol, flash);
	/* belt */
	part(fb, cx, facing, -(tw / 2), hipY - 2, tw, 3, accent, ol, flash);
	/* chest panel */
	if (tw >= 10) fbRect(fb, facing > 0 ? cx - 1 : cx - 2, topY + 3 + yoff, 3, torsoH - 6, shirtD);

	/* ---- front leg ---- */
	part(fb, cx, facing, 1 + legSwing, hipY - legLiftB, legW, legH + legLiftB, pants, ol, flash);
	part(fb, cx, facing, 1 + legSwing, gy - 3, legW, 3, boot, ol, flash);

	/* ---- head ---- */
	part(fb, cx, facing, hx, headY + yoff, headW, headH, skin, ol, flash);

	/* ---- hair / headgear per character ---- */
	switch (id) {
	case CH_KAI: {
		/* spiky hair + red headband */
		part(fb, cx, facing, hx - 1, headY - 2 + yoff, headW + 2, 4, hair, ol, flash);
		part(fb, cx, facing, hx, headY - 4 + yoff, 3, 3, hair, ol, flash);
		part(fb, cx, facing, hx + headW - 4, headY - 4 + yoff, 3, 3, hair, ol, flash);
		part(fb, cx, facing, hx + headW / 2 - 2, headY - 5 + yoff, 4, 3, hair, ol, flash);
		part(fb, cx, facing, hx - 1, headY + 2 + yoff, headW + 2, 2, accent, ol, flash);
		break;
	}
	case CH_ZIP: {
		/* brown hair tuft + cyan goggles */
		part(fb, cx, facing, hx - 1, headY - 2 + yoff, headW + 2, 4, hair, ol, flash);
		part(fb, cx, facing, hx + headW - 3, headY - 5 + yoff, 3, 4, hair, ol, flash);
		part(fb, cx, facing, hx, headY + 3 + yoff, headW, 3, accent, ol, flash);
		fbRect(fb, facing > 0 ? cx + 2 : cx - 4, headY + 4 + yoff, 3, 2, eye);
		/* scarf tail */
		part(fb, cx, facing, -(tw / 2) - 4 + (t & 4 ? 1 : 0), topY + 1 + yoff, 5, 3, accent, ol, flash);
		break;
	}
	case CH_RAZE: {
		/* bald top with dark beard, shoulder pads */
		part(fb, cx, facing, hx + 1, headY + headH - 4 + yoff, headW - 2, 4, hair, ol, flash);
		part(fb, cx, facing, -(tw / 2) - 3, topY - 1 + yoff, 5, 6, accent, ol, flash);
		part(fb, cx, facing, tw / 2 - 2, topY - 1 + yoff, 5, 6, accent, ol, flash);
		break;
	}
	case CH_NOVA: {
		/* long silver hair + purple visor */
		part(fb, cx, facing, hx - 1, headY - 2 + yoff, headW + 2, 4, hair, ol, flash);
		part(fb, cx, facing, -(headW / 2) - 2, headY + 1 + yoff, 3, headH + 2, hair, ol, flash);
		part(fb, cx, facing, hx + 1, headY + 3 + yoff, headW - 2, 2, accent, ol, flash);
		break;
	}
	}

	/* eye (facing side) */
	if (pose != POSE_HURT) {
		int ex = facing > 0 ? cx + 1 : cx - 3;
		fbRect(fb, ex, headY + (id == CH_NOVA ? 6 : 4) + yoff, 2, 2, eye);
	}

	/* scarf tail for ZIP when running */
	if (id == CH_ZIP && pose == POSE_RUN) {
		part(fb, cx, facing, -(tw / 2) - 5 - legSwing, topY + 2 + yoff, 5, 3, accent, ol, flash);
	}

	/* ---- front arm ---- */
	if (armFrontFwd > 0) {
		int ay = topY + torsoH / 4 + yoff;
		part(fb, cx, facing, tw / 2 - 1, ay, armFrontFwd + armW, armW, skin, ol, flash);
		/* fist */
		part(fb, cx, facing, tw / 2 - 1 + armFrontFwd + armW - 1, ay - 1, armW + 1, armW + 2, accent, ol, flash);
	} else if (pose == POSE_HURT) {
		part(fb, cx, facing, tw / 2 - 1, topY - 2 + yoff, armW, torsoH, shirt, ol, flash);
	} else {
		part(fb, cx, facing, tw / 2 - armW + 1, topY + 3 + yoff, armW, torsoH - 2, shirt, ol, flash);
	}
}

void drawPortrait(u16 *fb, int id, int x, int y)
{
	const CharDef *d = &chars[id];
	u16 bg = d->cShirtD;
	u16 ol = COL_OUTLINE;

	fbRect(fb, x, y, 32, 32, bg);
	fbFrame(fb, x, y, 32, 32, ol);
	/* shoulders */
	fbRect(fb, x + 4, y + 24, 24, 7, d->cShirt);
	fbFrame(fb, x + 4, y + 24, 24, 7, ol);
	fbRect(fb, x + 14, y + 24, 4, 7, d->cAccent);
	/* head */
	fbRect(fb, x + 9, y + 7, 14, 15, d->cSkin);
	fbFrame(fb, x + 9, y + 7, 14, 15, ol);
	/* hair + details */
	switch (id) {
	case CH_KAI:
		fbRect(fb, x + 8, y + 4, 16, 5, d->cHair);
		fbFrame(fb, x + 8, y + 4, 16, 5, ol);
		fbRect(fb, x + 11, y + 1, 3, 4, d->cHair);
		fbRect(fb, x + 17, y + 1, 3, 4, d->cHair);
		fbRect(fb, x + 8, y + 9, 16, 2, d->cAccent);
		fbRect(fb, x + 12, y + 13, 2, 3, d->cEye);
		fbRect(fb, x + 18, y + 13, 2, 3, d->cEye);
		break;
	case CH_ZIP:
		fbRect(fb, x + 8, y + 4, 16, 5, d->cHair);
		fbFrame(fb, x + 8, y + 4, 16, 5, ol);
		fbRect(fb, x + 9, y + 11, 14, 3, d->cAccent);
		fbRect(fb, x + 11, y + 12, 3, 2, d->cEye);
		fbRect(fb, x + 18, y + 12, 3, 2, d->cEye);
		break;
	case CH_RAZE:
		fbRect(fb, x + 10, y + 18, 12, 4, d->cHair);
		fbRect(fb, x + 11, y + 12, 3, 2, d->cEye);
		fbRect(fb, x + 18, y + 12, 3, 2, d->cEye);
		fbRect(fb, x + 3, y + 22, 7, 4, d->cAccent);
		fbRect(fb, x + 22, y + 22, 7, 4, d->cAccent);
		break;
	case CH_NOVA:
		fbRect(fb, x + 8, y + 4, 16, 5, d->cHair);
		fbFrame(fb, x + 8, y + 4, 16, 5, ol);
		fbRect(fb, x + 6, y + 7, 4, 16, d->cHair);
		fbRect(fb, x + 10, y + 11, 13, 3, d->cAccent);
		fbRect(fb, x + 12, y + 12, 3, 2, d->cEye);
		fbRect(fb, x + 18, y + 12, 3, 2, d->cEye);
		break;
	}
}
