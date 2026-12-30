// For lodpack.py: how much of each triangle can be seen from outside, from all sides, when one dot is this wide. gcc -O3 -shared -fPIC -o unseen_far.so unseen_far.c -lm
#include <math.h>
#include <stdlib.h>
#include <string.h>
// v: 9 numbers for each triangle, seen: the most dots it covers in any picture. up: also from straight above. twosided is how the game draws our map or not
void seen_from(const float *v, int n, float dot, int two, int *seen)
{
    float mid[3] = { 0, 0, 0 }, r = 0, lo[3] = { 1e9f, 1e9f, 1e9f }, hi[3] = { -1e9f, -1e9f, -1e9f };
    for (int i = 0; i < n * 3; i++) for (int k = 0; k < 3; k++) { lo[k] = fminf(lo[k], v[i * 3 + k]); hi[k] = fmaxf(hi[k], v[i * 3 + k]); }
    for (int k = 0; k < 3; k++) mid[k] = (lo[k] + hi[k]) / 2;
    for (int i = 0; i < n * 3; i++) { float d = 0; for (int k = 0; k < 3; k++) d += (v[i * 3 + k] - mid[k]) * (v[i * 3 + k] - mid[k]); r = fmaxf(r, sqrtf(d)); }
    int w = (int)(2 * r / dot) + 3;
    if (w > 5000) { w = 5000; dot = 2 * r / (w - 3); }
    int *id = malloc(w * w * 4), *count = malloc(n * 4);
    float *z = malloc(w * w * 4);
    memset(seen, 0, n * 4);
    static const float els[] = { -.15f, .12f, .55f, 1.0f, 1.55f };
    for (int e = 0; e < 5; e++) for (int a = 0; a < (e == 4 ? 1 : 12); a++) {
        float el = els[e], az = (a + e * .37f) * 6.2831853f / 12, D[3] = { cosf(el) * cosf(az), sinf(el), cosf(el) * sinf(az) }, R[3] = { -sinf(az), 0, cosf(az) }, U[3] = { D[1] * R[2] - D[2] * R[1], D[2] * R[0] - D[0] * R[2], D[0] * R[1] - D[1] * R[0] };
        for (int i = 0; i < w * w; i++) { id[i] = -1; z[i] = -1e9f; }
        for (int t = 0; t < n; t++) {
            float X[3], Y[3], Z[3];
            for (int c = 0; c < 3; c++) { const float *p = v + t * 9 + c * 3; float q[3] = { p[0] - mid[0], p[1] - mid[1], p[2] - mid[2] };
                X[c] = (q[0] * R[0] + q[1] * R[1] + q[2] * R[2] + r) / dot + 1; Y[c] = (q[0] * U[0] + q[1] * U[1] + q[2] * U[2] + r) / dot + 1; Z[c] = q[0] * D[0] + q[1] * D[1] + q[2] * D[2]; }
            float ar = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]);
            if (fabsf(ar) < 1e-6f) continue;
            int x0 = (int)fmaxf(0, floorf(fminf(X[0], fminf(X[1], X[2])))), x1 = (int)fminf(w - 1, ceilf(fmaxf(X[0], fmaxf(X[1], X[2])))), y0 = (int)fmaxf(0, floorf(fminf(Y[0], fminf(Y[1], Y[2])))), y1 = (int)fminf(w - 1, ceilf(fmaxf(Y[0], fmaxf(Y[1], Y[2]))));
            for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
                float px = x + .5f, py = y + .5f, b = ((X[1] - px) * (Y[2] - py) - (X[2] - px) * (Y[1] - py)) / ar, c = ((X[2] - px) * (Y[0] - py) - (X[0] - px) * (Y[2] - py)) / ar, d = 1 - b - c;
                if (b < 0 || c < 0 || d < 0) continue;
                float zz = b * Z[0] + c * Z[1] + d * Z[2];
                if (zz > z[y * w + x]) { z[y * w + x] = zz; id[y * w + x] = t; }
            }
        }
        memset(count, 0, n * 4);
        for (int i = 0; i < w * w; i++) if (id[i] >= 0) count[id[i]]++;
        for (int t = 0; t < n; t++) if (count[t] > seen[t]) seen[t] = count[t];
    }
    free(id); free(z); free(count);
}
// One picture of it, to look at: v: x y z u v l for each corner; tex: w x w x 3
void draw_it(const float *v, int n, const unsigned char *tex, int tw, float az, float el, const float *mid, float scale, unsigned char *out, int w)
{
    float D[3] = { cosf(el) * cosf(az), sinf(el), cosf(el) * sinf(az) }, R[3] = { -sinf(az), 0, cosf(az) }, U[3] = { D[1] * R[2] - D[2] * R[1], D[2] * R[0] - D[0] * R[2], D[0] * R[1] - D[1] * R[0] };
    float *z = malloc(w * w * 4);
    for (int i = 0; i < w * w; i++) z[i] = -1e9f;
    for (int t = 0; t < n; t++) {
        float X[3], Y[3], Z[3];
        const float *p = v + t * 18;
        for (int c = 0; c < 3; c++) { const float *q0 = p + c * 6; float q[3] = { q0[0] - mid[0], q0[1] - mid[1], q0[2] - mid[2] };
            X[c] = (q[0] * R[0] + q[1] * R[1] + q[2] * R[2]) * scale + w / 2.f; Y[c] = w / 2.f - (q[0] * U[0] + q[1] * U[1] + q[2] * U[2]) * scale; Z[c] = q[0] * D[0] + q[1] * D[1] + q[2] * D[2]; }
        float ar = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]);
        if (fabsf(ar) < 1e-6f) continue;
        int x0 = (int)fmaxf(0, floorf(fminf(X[0], fminf(X[1], X[2])))), x1 = (int)fminf(w - 1, ceilf(fmaxf(X[0], fmaxf(X[1], X[2])))), y0 = (int)fmaxf(0, floorf(fminf(Y[0], fminf(Y[1], Y[2])))), y1 = (int)fminf(w - 1, ceilf(fmaxf(Y[0], fmaxf(Y[1], Y[2]))));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            float px = x + .5f, py = y + .5f, b = ((X[1] - px) * (Y[2] - py) - (X[2] - px) * (Y[1] - py)) / ar, c = ((X[2] - px) * (Y[0] - py) - (X[0] - px) * (Y[2] - py)) / ar, d = 1 - b - c;
            if (b < 0 || c < 0 || d < 0) continue;
            float zz = b * Z[0] + c * Z[1] + d * Z[2];
            if (zz <= z[y * w + x]) continue;
            z[y * w + x] = zz;
            float u = b * p[3] + c * p[9] + d * p[15], vv = b * p[4] + c * p[10] + d * p[16], l = (b * p[5] + c * p[11] + d * p[17]) / 255 * 1.2f;
            int tx = (int)((u - floorf(u)) * tw) % tw, ty = (int)((1 - (vv - floorf(vv))) * tw) % tw;
            for (int k = 0; k < 3; k++) { float o = tex[(ty * tw + tx) * 3 + k] * l; out[(y * w + x) * 3 + k] = o > 255 ? 255 : (unsigned char)o; }
        }
    }
    free(z);
}
