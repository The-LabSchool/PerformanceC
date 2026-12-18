#include <iostream>
#include <sstream>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <memory>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define RGBA(r, g, b, a)                         \
    ((uint32_t)(((uint32_t)(uint8_t)(a) << 24) | \
                ((uint32_t)(uint8_t)(b) << 16) | \
                ((uint32_t)(uint8_t)(g) << 8) |  \
                (uint32_t)(uint8_t)(r)))

#define RGBA_R(c) ((uint8_t)((uint32_t)(c)))
#define RGBA_G(c) ((uint8_t)((uint32_t)(c) >> 8))
#define RGBA_B(c) ((uint8_t)((uint32_t)(c) >> 16))
#define RGBA_A(c) ((uint8_t)((uint32_t)(c) >> 24))

const int COMP = 4;
typedef uint32_t color_t;

struct split
{
    uint16_t r;
    uint16_t g;
    uint16_t b;

    split(color_t color) : r((uint16_t)RGBA_R(color)), g((uint16_t)RGBA_G(color)), b((uint16_t)RGBA_B(color)) {}
};

std::unique_ptr<color_t[]> fill_mandelbrot(const int width, const int height, const int max_iter, const double y_max,
                                           const double x_max, const double y_min, const double x_min)
{
    std::unique_ptr<color_t[]> img(new color_t[width * height]);

    const color_t palette[] = {
        RGBA(66, 30, 15, 255),    // dark brown
        RGBA(25, 7, 26, 255),     // dark violet
        RGBA(9, 1, 47, 255),      // darkest blue
        RGBA(4, 4, 73, 255),      // blue 5
        RGBA(0, 7, 100, 255),     // blue 4
        RGBA(12, 44, 138, 255),   // blue 3
        RGBA(24, 82, 177, 255),   // blue 2
        RGBA(57, 125, 209, 255),  // blue 1
        RGBA(134, 181, 229, 255), // blue 0
        RGBA(211, 236, 248, 255), // lightest blue
        RGBA(241, 233, 191, 255), // lightest yellow
        RGBA(248, 201, 95, 255),  // light yellow
        RGBA(255, 170, 0, 255),   // dirty yellow
        RGBA(204, 128, 0, 255),   // dark yellow
        RGBA(153, 87, 0, 255),    // darkest yellow
        RGBA(106, 52, 3, 255),    // dark brown
    };
    const int palette_len = sizeof(palette) / sizeof(palette[0]);

    for (int row = 0; row < height; row++)
    {
        double ci = y_max - row * (y_max - y_min) / (height - 1);

        for (int col = 0; col < width; col++)
        {
            double cr = x_min + col * (x_max - x_min) / (width - 1);

            /* Iterate z = z^2 + c, starting from z = 0 */
            double zr = 0.0, zi = 0.0;
            int iter = 0;
            while (zr * zr + zi * zi <= 4.0 && iter < max_iter)
            {
                double tmp = zr * zr - zi * zi + cr;
                zi = 2.0 * zr * zi + ci;
                zr = tmp;
                iter++;
            }

            color_t color;
            if (iter == max_iter)
                color = RGBA(0, 0, 0, 255);
            else
                color = palette[iter % palette_len];

            img[row * width + col] = color;
        }
    }

    return img;
}

std::unique_ptr<color_t[]> clone_img(const std::unique_ptr<color_t[]> &img, const int width, const int height)
{
    std::unique_ptr<color_t[]> new_img(new color_t[width * height]);

    const int size = width * height;
    for (int i = 0; i < size; i++)
        new_img[i] = img[i];

    return new_img;
}

color_t pixel_mean(color_t a, color_t b, color_t c)
{
    split A(a), B(b), C(c);
    return RGBA((A.r + B.r + C.r) / 3,
                (A.g + B.g + C.g) / 3,
                (A.b + B.b + C.b) / 3, 255);
}

const int TILE_SIZE = 512;

void box_blur_tiled(std::unique_ptr<color_t[]> &img, std::unique_ptr<color_t[]> &tile, const int width, const int height)
{
    const color_t black = RGBA(0, 0, 0, 255);
    const int size = width * height;
    const int tile_width = TILE_SIZE;
    const int tile_height = TILE_SIZE;

    const int max_y_tile = height / tile_height;
    const int max_x_tile = width / tile_width;

    for (int ty = 0; ty < max_y_tile; ty++)
    {
        const int h = tile_height;
        for (int tx = 0; tx < max_x_tile; tx++)
        {
            const int w = tile_width;

            const int real_x = tx * tile_width;
            const int real_y = ty * tile_height;

            for (int y = -1; y < h + 1; y++)
                for (int x = 0; x < w; x++)
                {
                    const int tile_pos = (y + 1) * tile_width + x;
                    const int img_pos = (real_y + y) * width + (real_x + x);
                    const bool out_bounds = img_pos < 0 || img_pos >= size;

                    tile[tile_pos] = pixel_mean(
                        (tx == 0 && x == 0) || out_bounds ? black : img[img_pos - 1],
                        out_bounds ? black : img[img_pos],
                        (tx == max_x_tile - 1 && x == w - 1) || out_bounds ? black : img[img_pos + 1]);
                }

            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++)
                {
                    const int tile_pos = (y + 1) * tile_width + x;
                    const int img_pos = (real_y + y) * width + (real_x + x);

                    img[img_pos] =
                        pixel_mean(
                            tile[tile_pos - tile_width],
                            tile[tile_pos],
                            tile[tile_pos + tile_width]);
                }
        }
    }
}

void box_blur(std::unique_ptr<color_t[]> &img, std::unique_ptr<color_t[]> &blurx, const int width, const int height)
{
    const color_t black = RGBA(0, 0, 0, 255);

    // horizontal
    for (int row = 0; row < height; row++)
    {
        const color_t *in = &img[row * width];
        color_t *out = &blurx[row * width];

        out[0] = pixel_mean(black, in[0], in[1]);
        for (int col = 1; col < width - 1; col++)
            out[col] = pixel_mean(in[col - 1], in[col], in[col + 1]);

        out[width - 1] = pixel_mean(in[width - 2], in[width - 1], black);
    }

    // vertical
    for (int col = 0; col < width; col++)
        img[col] = pixel_mean(black, blurx[col], blurx[width + col]);

    for (int row = 1; row < height - 1; row++)
        for (int col = 0; col < width; col++)
            img[row * width + col] = pixel_mean(blurx[(row - 1) * width + col],
                                                blurx[row * width + col],
                                                blurx[(row + 1) * width + col]);

    const int last = (height - 1) * width;
    for (int col = 0; col < width; col++)
        img[last + col] = pixel_mean(blurx[last - width + col], blurx[last + col], black);
}

int main(int argc, char *argv[])
{
    const int width = (argc > 1) ? atoi(argv[1]) : 1920 * 5;
    const int height = (argc > 2) ? atoi(argv[2]) : 1024 * 5;
    const int max_iter = (argc > 3) ? atoi(argv[3]) : 10;
    const int n_exp = 100;

    const double x_min = -2.2, x_max = 1.0;
    const double y_min = -1.2, y_max = 1.2;

    std::unique_ptr<color_t[]> blurx(new color_t[width * height]);
    std::unique_ptr<color_t[]> tile(new color_t[(TILE_SIZE + 2) * TILE_SIZE]);

    std::unique_ptr<color_t[]> img = fill_mandelbrot(width, height, max_iter, y_max, x_max, y_min, x_min);
    auto clone = clone_img(img, width, height);

    // warmup
    for (int i = 0; i < 100; i++)
        box_blur_tiled(clone, tile, width, height);

    std::cout << "(warmup) first byte: " << clone[0] << std::endl;

    double total_time = 0;
    for (int i = 0; i < n_exp; i++)
    {
        auto start = std::chrono::steady_clock::now();
        box_blur_tiled(clone, tile, width, height);
        auto end = std::chrono::steady_clock::now();
        total_time += std::chrono::duration<double, std::milli>(end - start).count();
    }

    const double mean_time = total_time / n_exp;

    std::cout << "mean_time (ms): " << mean_time << std::endl;
    std::cout << "first byte:" << clone[0] << std::endl;
    std::cout << "------------------------------------" << std::endl;

    // if (!stbi_write_png("mandel.png", width, height, COMP, img.get(), sizeof(color_t) * width))
    // {
    //     std::cerr << "Failed to write mandel.png\n";
    //     return 1;
    // }

    return 0;
}
