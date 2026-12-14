#include "art.h"
#include "ui.h"

static int alpha(const unsigned char *m, int u, int v)
{
    int i;
    if (u < 0 || v < 0 || u >= ART_N || v >= ART_N) return 0;
    i = v * ART_N + u;
    return (i & 1) ? m[i >> 1] >> 4 : m[i >> 1] & 15;
}

/* area average of the source pixels that fall into target pixel (px, py) */
static int sample(const unsigned char *m, int px, int py, int size, int mirror)
{
    if (size > ART_N) {      /* enlarging: interpolate, then sharpen the edge again */
        double fu = (px + 0.5) * ART_N / size - 0.5, fv = (py + 0.5) * ART_N / size - 0.5, a;
        int iu = (int)(fu + 1) - 1, iv = (int)(fv + 1) - 1, c[4], k;
        double du = fu - iu, dv = fv - iv;
        for (k = 0; k < 4; k++) {
            int cu = iu + (k & 1), cv = iv + (k >> 1);
            c[k] = alpha(m, mirror ? ART_N - 1 - cu : cu, cv);
        }
        a = ((c[0] * (1 - du) + c[1] * du) * (1 - dv) + (c[2] * (1 - du) + c[3] * du) * dv) * 17;
        a = (a - 128) * size / ART_N * 0.7 + 128;
        return a < 0 ? 0 : a > 255 ? 255 : (int)a;
    }
    int u0 = px * ART_N / size, u1 = (px + 1) * ART_N / size, v0 = py * ART_N / size,
        v1 = (py + 1) * ART_N / size, u, v, s = 0, n = 0;
    if (u1 <= u0) u1 = u0 + 1;
    if (v1 <= v0) v1 = v0 + 1;
    for (v = v0; v < v1; v++)
        for (u = u0; u < u1; u++) { s += alpha(m, mirror ? ART_N - 1 - u : u, v); n++; }
    return s * 255 / (15 * n);
}

static int mix(int fg, int bg, int a)
{
    int g = (bg & 255) + ((fg & 255) - (bg & 255)) * a / 255;
    return g * 0x010101;
}

static void run_blit(const unsigned char *m, int x, int y, int size, int fill, int mirror, int fg, int bg)
{
    int px, py, t = size / 40 + 2;
    for (py = 0; py < size; py++) {
        int start = 0, prev = -1;
        for (px = 0; px <= size; px++) {
            int c = -1;
            if (px < size) {
                int a = sample(m, px, py, size, mirror);
                if (a > 24) {
                    int f = fg;
                    if (fill == ART_GREY) f = 0x909090;
                    else if (fill == ART_STRIPES) f = ((px + py) / (t + 1)) & 1 ? WHITE : BLACK;
                    else if (fill == ART_DOTS) {
                        int p = 2 * t + 3, dx = px % p - p / 2, dy = py % p - p / 2;
                        f = dx * dx + dy * dy <= t * t * 2 / 3 ? WHITE : BLACK;
                    }
                    if (fill == ART_STRIPES || fill == ART_DOTS || fill == ART_OUTLINE) {
                        int edge = sample(m, px - t, py, size, mirror) < 128 || sample(m, px + t, py, size, mirror) < 128 ||
                                   sample(m, px, py - t, size, mirror) < 128 || sample(m, px, py + t, size, mirror) < 128;
                        if (fill == ART_OUTLINE) f = edge ? BLACK : WHITE;
                        else if (edge) f = BLACK;
                    }
                    c = mix(f, bg, a);
                }
            }
            if (c != prev) {
                if (prev >= 0) FillArea(x + start, y + py, px - start, 1, prev);
                start = px;
                prev = c;
            }
        }
    }
}

void art_draw(const unsigned char *m, int x, int y, int size, int fill, int flags)
{
    run_blit(m, x, y, size, fill, flags & ART_MIRROR, BLACK, WHITE);
}

void art_tint(const unsigned char *m, int x, int y, int size, int fg, int bg)
{
    run_blit(m, x, y, size, ART_SOLID, 0, fg, bg);
}
