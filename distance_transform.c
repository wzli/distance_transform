/*
    Algorithm is based on (but modified to work without an intermediate buffer):
    Distance Transforms of Sampled Functions
    P. Felzenszwalb, D. Huttenlocher
    Theory of Computing, Vol. 8, No. 19, September 2012
*/

#include <limits.h>
#include <stdint.h>

// helpers functions

static inline int min(int x, int y) {
    return x < y ? x : y;
}

static inline int64_t parabola_intersection(int x2, int y2, int x1, int y1) {
    int64_t dx = (int64_t)x2 - x1;
    int64_t num = dx * ((int64_t)x2 + x1) + (int64_t)y2 - y1;
    int64_t den = 2 * dx;
    int64_t q = num / den;
    return (num % den > 0) ? q + 1 : q;
}

// manhattan distance transform

void manhattan_distance_transform_1d(int* dst, const int* src, int len, int stride) {
    if (len <= 0) {
        return;
    }
    dst[0] = src[0];
    for (int i = 1; i < len; ++i) {
        int prev = dst[(i - 1) * stride];
        dst[i * stride] = min(prev < INT_MAX ? prev + 1 : INT_MAX, src[i * stride]);
    }
    for (int i = len - 2; i >= 0; --i) {
        int next = dst[(i + 1) * stride];
        dst[i * stride] = min(next < INT_MAX ? next + 1 : INT_MAX, dst[i * stride]);
    }
}

void manhattan_distance_transform_2d(int* dst, const int* src, int x_len, int y_len) {
    if (x_len <= 0 || y_len <= 0) {
        return;
    }
    for (int x = 0; x < x_len; ++x) {
        manhattan_distance_transform_1d(dst + x, src + x, y_len, x_len);
    }
    for (int y = 0; y < y_len; ++y, dst += x_len) {
        manhattan_distance_transform_1d(dst, dst, x_len, 1);
    }
}

// square distance transform

void square_distance_transform_1d(int* dst, const int* src, int len, int stride) {
    if (len <= 0) {
        return;
    }
    dst[0] = 0;
    int envelope_i = 0;
    int64_t envelope_start = 0;
    for (int x = 1; x < len; ++x) {
        for (;;) {
            int envelope_x = dst[envelope_i * stride];
            int64_t intersection =
                    parabola_intersection(x, src[x * stride], envelope_x, src[envelope_x * stride]);
            if (envelope_i == 0 && intersection <= 0) {
                dst[0] = x;
                envelope_start = 0;
                break;
            }
            if (envelope_start < intersection) {
                ++envelope_i;
                dst[envelope_i * stride] = x;
                envelope_start = intersection;
                break;
            }
            if (!--envelope_i) {
                envelope_start = 0;
                continue;
            }
            envelope_x = dst[envelope_i * stride];
            int prev_envelope_x = dst[(envelope_i - 1) * stride];
            envelope_start = parabola_intersection(envelope_x, src[envelope_x * stride],
                    prev_envelope_x, src[prev_envelope_x * stride]);
        }
    }
    while (envelope_i > 0 && envelope_start >= len) {
        if (!--envelope_i) {
            envelope_start = 0;
            break;
        }
        int envelope_x = dst[envelope_i * stride];
        int prev_envelope_x = dst[(envelope_i - 1) * stride];
        envelope_start = parabola_intersection(envelope_x, src[envelope_x * stride],
                prev_envelope_x, src[prev_envelope_x * stride]);
    }
    int last_envelope_x = dst[envelope_i * stride];
    int envelope_end = len - 1;
    for (; envelope_end > envelope_start; --envelope_end) {
        dst[envelope_end * stride] = last_envelope_x;
    }
    while (--envelope_i > 0) {
        int envelope_x = dst[envelope_i * stride];
        int prev_envelope_x = dst[(envelope_i - 1) * stride];
        envelope_start = parabola_intersection(envelope_x, src[envelope_x * stride],
                prev_envelope_x, src[prev_envelope_x * stride]);
        for (int x = envelope_start; x < envelope_end; ++x) {
            dst[(x + 1) * stride] = envelope_x;
        }
        envelope_end = envelope_start;
    }
    while (envelope_start-- > 0) {
        dst[(envelope_start + 1) * stride] = dst[0];
    }
    for (int x = 0; x < len; ++x) {
        int envelope_x = (x + 1 < len) ? dst[(x + 1) * stride] : last_envelope_x;
        int dx = x - envelope_x;
        int64_t d = (int64_t)src[envelope_x * stride] + (int64_t)dx * dx;
        dst[x * stride] = d > INT_MAX ? INT_MAX : (int)d;
        dst[x * stride] = min(dst[x * stride], src[x * stride]);
    }
}

void square_distance_transform_2d(int* dst, const int* src, int x_len, int y_len) {
    if (x_len <= 0 || y_len <= 0) {
        return;
    }
    for (int y = y_len - 1; y >= 0; --y) {
        for (int x = x_len - 1; x >= 0; --x) {
            dst[x + 1 + (y + 1) * (x_len + 1)] = src[x + y * x_len];
        }
    }
    dst += x_len + 1;
    for (int x = 0; x < x_len; ++x, ++dst) {
        square_distance_transform_1d(dst, dst + 1, y_len, x_len + 1);
    }
    dst -= 2 * x_len + 1;
    for (int y = 0; y < y_len; ++y, dst += x_len) {
        square_distance_transform_1d(dst, dst + y + x_len + 1, x_len, 1);
    }
}
