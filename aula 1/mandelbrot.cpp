#include <iostream>
#include <sstream>
#include <chrono>
#include <cmath>

std::ostringstream print_mandelbrot(const int width, const int height, const int max_iter, const double y_max,
                                    const double x_max, const double y_min, const double x_min)
{
    const char *palette = " .:-=+*#%@";
    const int palette_len = 10;

    std::ostringstream ss;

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

            /* Map the iteration count to a character */
            char ch;
            if (iter == max_iter)
                ch = '@'; /* inside the set */
            else
                ch = palette[iter % (palette_len - 1)];
            ss << ch;
        }
        ss << '\n';
    }

    return ss;
}

int main(int argc, char *argv[])
{
    const int width = (argc > 1) ? atoi(argv[1]) : 80;
    const int height = (argc > 2) ? atoi(argv[2]) : 32;
    const int max_iter = (argc > 3) ? atoi(argv[3]) : 100;

    /* Region of the complex plane to draw */
    const double x_min = -2.2, x_max = 1.0;
    const double y_min = -1.2, y_max = 1.2;

    std::cout << print_mandelbrot(width, height, max_iter, y_max, x_max, y_min, x_min).str() << std::endl;

    return 0;
}