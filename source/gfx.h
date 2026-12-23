#ifndef GFX_H
#define GFX_H

#include <nds.h>

#define SW 256
#define SH 192

/* 15-bit color with the bitmap "opaque" bit set. r,g,b in 0..31. */
#define C15(r, g, b) ((u16)(0x8000 | ((r) & 31) | (((g) & 31) << 5) | (((b) & 31) << 10)))
/* 24-bit RGB helper, r,g,b in 0..255. */
#define C(r, g, b) C15((r) >> 3, (g) >> 3, (b) >> 3)

extern u16 *fbTop;
extern u16 *fbSub;

void gfxInit(void);
void gfxFlip(void);

void fbFill(u16 *fb, u16 c);
void fbRect(u16 *fb, int x, int y, int w, int h, u16 c);
void fbFrame(u16 *fb, int x, int y, int w, int h, u16 c);
void fbCircle(u16 *fb, int cx, int cy, int r, u16 c);
void fbRing(u16 *fb, int cx, int cy, int r, int thick, u16 c);
void fbLine(u16 *fb, int x0, int y0, int x1, int y1, u16 c);
void fbBlendRect(u16 *fb, int x, int y, int w, int h, u16 c, int alpha); /* alpha 0..32 */
void fbGradRect(u16 *fb, int x, int y, int w, int h, u16 top, u16 bot);
void fbFillDma(u16 *fb, u16 c);

int textWidth(const char *s, int scale);
void textDraw(u16 *fb, int x, int y, const char *s, u16 c, int scale);
void textDrawShadow(u16 *fb, int x, int y, const char *s, u16 c, int scale);
void textCenter(u16 *fb, int y, const char *s, u16 c, int scale);
void textCenterShadow(u16 *fb, int y, const char *s, u16 c, int scale);

#endif
