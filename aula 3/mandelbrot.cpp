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

void invert_mandelbrot(std::unique_ptr<color_t[]> &img, const int width, const int height)
{
    for (int row = 0; row < height; row++)
    {
        for (int col = 0; col < width; col++)
        {
            uint32_t pixel = img[row * width + col];
            uint8_t r = RGBA_R(pixel);
            uint8_t g = RGBA_G(pixel);
            uint8_t b = RGBA_B(pixel);

            img[row * width + col] = RGBA(255 - r, 255 - g, 255 - b, 255);
        }
    }
}

int main(int argc, char *argv[])
{
    const int width = (argc > 1) ? atoi(argv[1]) : 1200;
    const int height = (argc > 2) ? atoi(argv[2]) : 900;
    const int max_iter = (argc > 3) ? atoi(argv[3]) : 100;

    const double x_min = -2.2, x_max = 1.0;
    const double y_min = -1.2, y_max = 1.2;

    std::unique_ptr<color_t[]> img = fill_mandelbrot(width, height, max_iter, y_max, x_max, y_min, x_min);

    // invert_mandelbrot(img, width, height);

    if (!stbi_write_png("mandel.png", width, height, COMP, img.get(), sizeof(color_t) * width))
    {
        std::cerr << "Failed to write mandel.png\n";
        return 1;
    }

    return 0;
}
