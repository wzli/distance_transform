# Distance Transform

Portable, in-place, zero-heap 1D and 2D squared Euclidean and Manhattan distance transforms written in dependency-free C99 for embedded microcontrollers.

Based on [Distance Transforms of Sampled Functions](http://cs.brown.edu/people/pfelzens/dt/) (P. Felzenszwalb and D. Huttenlocher, *Theory of Computing*, Vol. 8, No. 19, September 2012), modified to run without an intermediate working buffer.

## Features

- **In-place operation:** 1D/2D Manhattan and 2D squared Euclidean transforms support `dst == src` (with the extra padding required by `square_distance_transform_2d`).
- **Zero dynamic allocation:** Uses only caller-provided buffers and stack scalars—no `malloc`/`free`.
- **Strided 1D & separable 2D:** Process arbitrary rows/columns via element stride or full 2D row-major grids.
- **Exact transforms:** Computes exact squared Euclidean (Felzenszwalb–Huttenlocher parabolic lower envelope) and Manhattan (L1) distance transforms of sampled `int` functions.
- **Linear time:** Runs in `O(len)` for 1D and `O(x_len * y_len)` for 2D.
- **Embedded-friendly C99:** Zero external dependencies (`distance_transform.c` has no `#include` directives or libc calls; `-lm` is only needed by the demo in `test.c`).

## API Reference

Include [`distance_transform.h`](./distance_transform.h). All buffers hold row-major `int` values, and `stride` is measured in `int` elements (not bytes).

| Function | Signature | Output units & semantics | Buffer size | In-place (`dst == src`) |
| --- | --- | --- | --- | --- |
| `manhattan_distance_transform_1d` | `void manhattan_distance_transform_1d(int* dst, const int* src, int len, int stride)` | L1 distance in elements: `min_j (src[j * stride] + \|i - j\|)` | `src` and `dst`: at least `len` elements spaced by `stride` | Yes |
| `manhattan_distance_transform_2d` | `void manhattan_distance_transform_2d(int* dst, const int* src, int x_len, int y_len)` | L1 distance in pixels (separable column then row pass) | `src` and `dst`: `x_len * y_len` | Yes |
| `square_distance_transform_1d` | `void square_distance_transform_1d(int* dst, const int* src, int len, int stride)` | Squared Euclidean distance in elements²: `min_j (src[j * stride] + (i - j)²)` | `src` and `dst`: at least `len` elements spaced by `stride` | **No** (buffers must not overlap) |
| `square_distance_transform_2d` | `void square_distance_transform_2d(int* dst, const int* src, int x_len, int y_len)` | Squared Euclidean distance in pixels² (separable column then row pass) | `src`: `x_len * y_len`; `dst`: **`(x_len + 1) * (y_len + 1)`** | Yes (if backing buffer holds `(x_len + 1) * (y_len + 1)`) |

### Notes

- **Input values:** For a binary distance transform, set feature/seed pixels to `0` and background pixels to a large finite sentinel well below `INT_MAX` (e.g. `0xFFFF`, as used in [`test.c`](./test.c)) so intermediate sums (`src + 1` or `src + dx * dx`) do not overflow `int`.
- **Output layout for `square_distance_transform_2d`:** Even though `dst` must have capacity `(x_len + 1) * (y_len + 1)` for scratch space during the separable passes, the final `x_len * y_len` result is written packed in row-major order at the start of `dst` (`dst[x + y * x_len]`).
- **Preconditions:** The implementation does not perform bounds or empty-dimension checks; callers should pass positive lengths (`len >= 1`, `x_len >= 1`, `y_len >= 1`).

## Requirements & Build

- A C99 compiler (`gcc` by default in [`Makefile`](./Makefile)).
- `make` to build the demo program (`test.c`).

### Build and run the demo

```sh
make
./build/test
```

Default `Makefile` settings:

- `CC ?= gcc`
- `CFLAGS ?= -std=c99 -Wall -Wextra -Wpedantic -Ofast -DDEBUG`
- `BUILD_DIR ?= ./build`
- `LDLIBS += -lm` (used by `sqrtf` in `test.c` only)

Remove build artifacts with:

```sh
make clean
```

### Use in another project

Copy [`distance_transform.h`](./distance_transform.h) and [`distance_transform.c`](./distance_transform.c) into your project and compile `distance_transform.c` alongside your sources:

```sh
gcc -std=c99 -O2 main.c distance_transform.c -o app
```

`distance_transform.c` does not require `-lm` or any standard library headers. Note that `distance_transform.h` does not currently include `extern "C"` guards, so wrap the `#include` in `extern "C" { ... }` when calling from C++.

## Usage

```c
#include "distance_transform.h"

#define WIDTH 1000

static int src_img[WIDTH * WIDTH];
static int dst_img[(WIDTH + 1) * (WIDTH + 1)];

int main(void) {
    /* Initialize src_img: 0 at feature/seed pixels, large sentinel (e.g. 0xFFFF) elsewhere. */
    for (int i = 0; i < WIDTH * WIDTH; ++i) {
        src_img[i] = 0xFFFF;
    }
    src_img[WIDTH / 2 + (WIDTH / 2) * WIDTH] = 0;

    /* Squared Euclidean distance transform; result is packed in dst_img[0 .. WIDTH*WIDTH - 1]. */
    square_distance_transform_2d(dst_img, src_img, WIDTH, WIDTH);

    /* Manhattan distance transform (can also pass src_img as dst to run in-place). */
    manhattan_distance_transform_2d(dst_img, src_img, WIDTH, WIDTH);
    return 0;
}
```

To run `square_distance_transform_2d` in-place, allocate `img[(WIDTH + 1) * (WIDTH + 1)]`, populate the first `WIDTH * WIDTH` elements, and call `square_distance_transform_2d(img, img, WIDTH, WIDTH)`.

## Demo

Running the bundled demo ([`test.c`](./test.c)) generates three 600 × 600 grayscale PGM (`P5`) images (pixel values clamped to `[0, 255]`, with `sqrtf` applied to the squared Euclidean output):

```sh
make
./build/test
```

Output:

```text
saved original.pgm
saved manhattan_distance_transform.pgm
saved square_distance_transform.pgm
```

*(Note: `test.c` prints `saved square_distance_transform.pgm`, while the file written to disk is `distance_transform.pgm`.)*

### Original Image
![Original Image](./original.png)

### Distance Transformed Image
![Distance Transform](./distance_transform.png)

### Manhattan Distance Transformed Image
![Manhattan Distance Transform](./manhattan_distance_transform.png)

## Project Structure

| File | Description |
| --- | --- |
| [`distance_transform.h`](./distance_transform.h) | Public C99 API declarations and aliasing/buffer-size comments |
| [`distance_transform.c`](./distance_transform.c) | In-place, zero-heap 1D/2D Manhattan and squared Euclidean implementations |
| [`test.c`](./test.c) | Demo generating 600 × 600 PGM outputs for both 2D transforms |
| [`Makefile`](./Makefile) | Builds `./build/test` with C99 and warning flags (`-Wall -Wextra -Wpedantic`) |
| [`LICENSE`](./LICENSE) | MIT License |
| [`original.png`](./original.png), [`distance_transform.png`](./distance_transform.png), [`manhattan_distance_transform.png`](./manhattan_distance_transform.png) | Sample input and transform output images (600 × 600 grayscale) |

## Related Repositories

- [wzli/micro_image_utils](https://github.com/wzli/micro_image_utils) — lightweight image processing library for embedded microcontrollers (includes `distance_transform` as a submodule)
- [wzli/CodeMapLocalization](https://github.com/wzli/CodeMapLocalization) — uses `wzli/micro_image_utils` as a submodule

## License

Licensed under the [MIT License](./LICENSE) — Copyright (c) 2020 WenZheng Li.
