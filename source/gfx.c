#include "gfx.h"
#include "font.h"

u16 *fbTop;
u16 *fbSub;

/* The top screen bitmap is double buffered in VRAM bank A + bank B (2 x 128KB).
 * fbTop always points to the back buffer. Rendering and the DMA copy go there,
 * so the displayed picture never shows a half drawn frame. gfxFlip() waits
 * for vblank and then makes the back buffer the visible one. */
#define TOP_PAGE_U16 (0x20000 / 2)
static int topBg = -1;
static int topBackPage;

void gfxInit(void)
{
	powerOn(POWER_ALL_2D);

	vramSetBankA(VRAM_A_MAIN_BG);
	vramSetBankB(VRAM_B_MAIN_BG);
	vramSetBankC(VRAM_C_SUB_BG);

	videoSetMode(MODE_5_2D);
	videoSetModeSub(MODE_5_2D);

	/* Page 1 is shown first; page 0 is the first back buffer. */
	topBg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 8, 0);
	int bs = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
	topBackPage = 0;
	fbTop = (u16 *)0x06000000;
	fbSub = bgGetGfxPtr(bs);

	lcdMainOnTop();
}

/* Show the page that was just drawn and point fbTop at the other page. */
void gfxFlip(void)
{
	swiWaitForVBlank();
	bgSetMapBase(topBg, topBackPage ? 8 : 0);
	topBackPage ^= 1;
	fbTop = (u16 *)0x06000000 + (topBackPage ? TOP_PAGE_U16 : 0);
}

/* Fast horizontal run fill. x0..x1 inclusive, already clipped. */
static inline void hrun(u16 *row, int x0, int x1, u16 c)
{
	int n = x1 - x0 + 1;
	if (n <= 0) return;
	u16 *p = row + x0;
	if (((unsigned long)p) & 2) {
		*p++ = c;
		n--;
	}
	if (n >= 2) {
		u32 cc = (u32)c | ((u32)c << 16);
		u32 *q = (u32 *)p;
		int pairs = n >> 1;
		while (pairs--) *q++ = cc;
		p += (n & ~1);
	}
	if (n & 1) *p = c;
}

/* DMA fill of the whole screen: VRAM writes from the CPU are slow. */
void fbFillDma(u16 *fb, u16 c)
{
	dmaFillWords((u32)c | ((u32)c << 16), fb, SW * SH * 2);
}

void fbFill(u16 *fb, u16 c)
{
	u32 cc = (u32)c | ((u32)c << 16);
	u32 *p = (u32 *)fb;
	int n = (SW * SH) / 2;
	while (n--) *p++ = cc;
}

void fbRect(u16 *fb, int x, int y, int w, int h, u16 c)
{
	if (x < 0) { w += x; x = 0; }
	if (y < 0) { h += y; y = 0; }
	if (x + w > SW) w = SW - x;
	if (y + h > SH) h = SH - y;
	if (w <= 0 || h <= 0) return;
	for (int j = 0; j < h; j++) hrun(fb + (y + j) * 256, x, x + w - 1, c);
}

void fbFrame(u16 *fb, int x, int y, int w, int h, u16 c)
{
	fbRect(fb, x, y, w, 1, c);
	fbRect(fb, x, y + h - 1, w, 1, c);
	fbRect(fb, x, y, 1, h, c);
	fbRect(fb, x + w - 1, y, 1, h, c);
}

void fbCircle(u16 *fb, int cx, int cy, int r, u16 c)
{
	int r2 = r * r;
	int dy0 = -r;
	if (cy + dy0 < 0) dy0 = -cy;
	int dy1 = r;
	if (cy + dy1 >= SH) dy1 = SH - 1 - cy;
	for (int dy = dy0; dy <= dy1; dy++) {
		int span = r2 - dy * dy;
		int dx = 0;
		while ((dx + 1) * (dx + 1) <= span) dx++;
		int x0 = cx - dx, x1 = cx + dx;
		if (x0 < 0) x0 = 0;
		if (x1 >= SW) x1 = SW - 1;
		hrun(fb + (cy + dy) * 256, x0, x1, c);
	}
}

/* Ring using two radii: outer filled circle minus inner filled circle. */
void fbRing(u16 *fb, int cx, int cy, int r, int thick, u16 c)
{
	int r2 = r - thick;
	if (r2 < 0) r2 = 0;
	for (int dy = -r; dy <= r; dy++) {
		int y = cy + dy;
		if (y < 0 || y >= SH) continue;
		int span = r * r - dy * dy;
		int dx = 0;
		while ((dx + 1) * (dx + 1) <= span) dx++;
		for (int x = cx - dx; x <= cx + dx; x++) {
			if (x < 0 || x >= SW) continue;
			if (r2 > 0) {
				int dy2 = dy;
				int in2 = dy2 * dy2 <= r2 * r2;
				int ix = x - cx;
				if (in2 && ix * ix + dy * dy <= r2 * r2) continue;
			}
			fb[y * 256 + x] = c;
		}
	}
}

void fbLine(u16 *fb, int x0, int y0, int x1, int y1, u16 c)
{
	int dx = x1 - x0, dy = y1 - y0;
	int sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1;
	if (dx < 0) dx = -dx;
	if (dy < 0) dy = -dy;
	int err = dx - dy;
	for (;;) {
		if (x0 >= 0 && x0 < SW && y0 >= 0 && y0 < SH) fb[y0 * 256 + x0] = c;
		if (x0 == x1 && y0 == y1) break;
		int e2 = err * 2;
		if (e2 > -dy) { err -= dy; x0 += sx; }
		if (e2 < dx) { err += dx; y0 += sy; }
	}
}

static int blend5(int s, int d, int a)
{
	return (s * a + d * (32 - a)) >> 5;
}

void fbBlendRect(u16 *fb, int x, int y, int w, int h, u16 c, int alpha)
{
	if (x < 0) { w += x; x = 0; }
	if (y < 0) { h += y; y = 0; }
	if (x + w > SW) w = SW - x;
	if (y + h > SH) h = SH - y;
	if (w <= 0 || h <= 0) return;
	int sr = c & 31, sg = (c >> 5) & 31, sb = (c >> 10) & 31;
	for (int j = 0; j < h; j++) {
		u16 *row = fb + (y + j) * 256 + x;
		for (int i = 0; i < w; i++) {
			u16 d = row[i];
			int r = blend5(sr, d & 31, alpha);
			int g = blend5(sg, (d >> 5) & 31, alpha);
			int b = blend5(sb, (d >> 10) & 31, alpha);
			row[i] = 0x8000 | r | (g << 5) | (b << 10);
		}
	}
}

void fbGradRect(u16 *fb, int x, int y, int w, int h, u16 top, u16 bot)
{
	if (h <= 0) return;
	int x0 = x < 0 ? 0 : x;
	int x1 = x + w;
	if (x1 > SW) x1 = SW;
	if (x1 <= x0) return;
	int tr = top & 31, tg = (top >> 5) & 31, tb = (top >> 10) & 31;
	int br = bot & 31, bg = (bot >> 5) & 31, bb = (bot >> 10) & 31;
	/* 16.16 fixed point step per row, so the loop has no divide */
	int dr = ((br - tr) << 16) / h;
	int dg = ((bg - tg) << 16) / h;
	int db = ((bb - tb) << 16) / h;
	int r = tr << 16, g = tg << 16, b = tb << 16;
	int cnt = x1 - x0;
	for (int j = 0; j < h; j++) {
		int yy = y + j;
		if (yy >= 0 && yy < SH) {
			u16 c = 0x8000 | ((r >> 16) & 31) | (((g >> 16) & 31) << 5) | (((b >> 16) & 31) << 10);
			hrun(fb + yy * 256, x0, x0 + cnt - 1, c);
		}
		r += dr;
		g += dg;
		b += db;
	}
}

int textWidth(const char *s, int scale)
{
	int n = 0;
	while (s[n]) n++;
	if (n == 0) return 0;
	return (n * 6 - 1) * scale;
}

void textDraw(u16 *fb, int x, int y, const char *s, u16 c, int scale)
{
	for (int i = 0; s[i]; i++) {
		unsigned char ch = (unsigned char)s[i];
		if (ch < 32 || ch > 126) ch = '?';
		const unsigned char *g = font5x7[ch - 32];
		int gx = x + i * 6 * scale;
		if (ch != ' ') {
			for (int col = 0; col < 5; col++) {
				unsigned char bits = g[col];
				for (int row = 0; row < 7; row++) {
					if (!(bits & (1 << row))) continue;
					int py = y + row * scale;
					int pxx = gx + col * scale;
					if (scale == 1) {
						if (pxx >= 0 && pxx < SW && py >= 0 && py < SH) fb[py * 256 + pxx] = c;
					} else {
						for (int sy = 0; sy < scale; sy++)
							for (int sx = 0; sx < scale; sx++) {
								int qx = pxx + sx, qy = py + sy;
								if (qx >= 0 && qx < SW && qy >= 0 && qy < SH) fb[qy * 256 + qx] = c;
							}
					}
				}
			}
		}
	}
}

void textDrawShadow(u16 *fb, int x, int y, const char *s, u16 c, int scale)
{
	textDraw(fb, x + scale, y + scale, s, C(0, 0, 0), scale);
	textDraw(fb, x, y, s, c, scale);
}

void textCenter(u16 *fb, int y, const char *s, u16 c, int scale)
{
	int w = textWidth(s, scale);
	textDraw(fb, (SW - w) / 2, y, s, c, scale);
}

void textCenterShadow(u16 *fb, int y, const char *s, u16 c, int scale)
{
	int w = textWidth(s, scale);
	textDrawShadow(fb, (SW - w) / 2, y, s, c, scale);
}
