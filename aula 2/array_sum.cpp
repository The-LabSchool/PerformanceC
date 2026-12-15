#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>

double sum_row(const std::vector<double> &v, const int n)
{
    double total = 0;

    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            total += v[i * n + j];
        }
    }

    return total;
}

int main(int argc, char *argv[])
{
    const int n_max = (argc > 1) ? atoi(argv[1]) : 1000;
    const int size = n_max * n_max;

    const int n_exp = 500;

    const int n_start = 128;
    const int n_step = 128;

    std::vector<double> v;
    v.reserve(size);

    for (int i = 0; i < size; i++)
        v.push_back(static_cast<double>(i));

    std::ofstream out("results.dat");
    out << "# n ns_per_el\n";

    int current_n = n_start;
    while (current_n < n_max)
    {
        // warmup
        double warmup_counter = 0.0;
        for (int i = 0; i < 100; i++)
            warmup_counter += sum_row(v, current_n);

        std::cout << "(" << current_n << ") " << warmup_counter << std::endl;

        double total_time = 0;
        double sum = 0;
        for (int i = 0; i < n_exp; i++)
        {
            auto start = std::chrono::steady_clock::now();
            sum += sum_row(v, current_n);
            auto end = std::chrono::steady_clock::now();
            total_time += std::chrono::duration<double, std::micro>(end - start).count();
        }

        const double mean_time = total_time / n_exp;
        const double per_el = mean_time * 1000.0 / (static_cast<double>(current_n) * current_n);
        out << current_n << " " << per_el << "\n";
        std::cout << "(" << current_n << ") mean_time (us): " << mean_time << std::endl;
        std::cout << "(" << current_n << ") per el (ns): " << per_el << std::endl;
        std::cout << "checksum:" << sum << std::endl;
        std::cout << "------------------------------------" << std::endl;

        current_n += n_step;
    }
}