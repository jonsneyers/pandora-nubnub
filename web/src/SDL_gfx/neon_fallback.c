/* Portable C versions of the NEON helpers in neon_helper.S (same rounding). */
#include <SDL.h>

/* d = (((s-d)*a+255)>>8)+d per color byte; the 4th byte is left alone */
void draw_hline_alpha_neon(Uint32 *dst, int count, Uint32 color, Uint32 alpha) {
	int a = (int)alpha, i;
	int c0 = color & 0xff, c1 = (color >> 8) & 0xff, c2 = (color >> 16) & 0xff;
	for (i = 0; i < count; i++) {
		Uint32 p = dst[i];
		int d0 = p & 0xff, d1 = (p >> 8) & 0xff, d2 = (p >> 16) & 0xff;
		d0 = (d0 + (((c0 - d0) * a + 255) >> 8)) & 0xff;
		d1 = (d1 + (((c1 - d1) * a + 255) >> 8)) & 0xff;
		d2 = (d2 + (((c2 - d2) * a + 255) >> 8)) & 0xff;
		dst[i] = (p & 0xff000000) | (d2 << 16) | (d1 << 8) | d0;
	}
	return;
}

/* black with inverted alpha: d = ((d*a)+255)>>8 */
void draw_hline_black_alpha_neon(Uint32 *dst, int count, Uint32 alpha) {
	int a = (int)alpha, i;
	for (i = 0; i < count; i++) {
		Uint32 p = dst[i];
		int d0 = p & 0xff, d1 = (p >> 8) & 0xff, d2 = (p >> 16) & 0xff;
		d0 = (d0 * a + 255) >> 8;
		d1 = (d1 * a + 255) >> 8;
		d2 = (d2 * a + 255) >> 8;
		dst[i] = (p & 0xff000000) | (d2 << 16) | (d1 << 8) | d0;
	}
	return;
}
