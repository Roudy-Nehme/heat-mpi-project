#include <cmath>
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

std::size_t idx(int i, int j, int N) {
    return static_cast<std::size_t>(j) * (N + 1) + i;
}

int main(int argc, char* argv[]) {
    int N = 8;
    double r = 0.2;
    int steps = 20;
    std::string case_name = "1";

    // Read command-line options.
    try {
        for (int k = 1; k < argc; ++k) {
            std::string option = argv[k];

            if (k + 1 >= argc) {
                std::cerr << "Missing value for " << option << "\n";
                return 1;
            }

            if (option == "--case") {
                case_name = argv[++k];
            } else if (option == "--N") {
                N = std::stoi(argv[++k]);
            } else if (option == "--r") {
                r = std::stod(argv[++k]);
            } else if (option == "--steps") {
                steps = std::stoi(argv[++k]);
            } else {
                std::cerr << "Unknown option: " << option << "\n";
                return 1;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Invalid argument: " << e.what() << "\n";
        return 1;
    }

    // Check input values and numerical stability.
    if (case_name != "1" && case_name != "2" && case_name != "V") {
        std::cerr << "Error: supported cases are 1, 2 and V\n";
        return 1;
    }

    if (N < 2 || steps < 0) {
        std::cerr << "Error: N must be >= 2 and steps >= 0\n";
        return 1;
    }

    if (!(r > 0.0 && r <= 0.25)) {
        std::cerr << "Error: unstable r. Require 0 < r <= 0.25\n";
        return 1;
    }

    std::vector<double> current(
        static_cast<std::size_t>(N + 1) * (N + 1), 0.0
    );
    std::vector<double> next(current.size(), 0.0);

    // Case 1: all four boundaries are hot.
    for (int j = 0; j <= N; ++j) {
        for (int i = 0; i <= N; ++i) {
            if (i == 0 || i == N || j == 0 || j == N) {
                const double boundary =
                    (case_name == "1" || (case_name == "2" && (j == 0 || j == N))) ? 1.0 : 0.0;
                current[idx(i, j, N)] = boundary;
                next[idx(i, j, N)] = boundary;
            } else if (case_name == "V") {
                constexpr double pi = 3.14159265358979323846;
                const double value =
                    std::sin(pi * i / N) * std::sin(pi * j / N);
                current[idx(i, j, N)] = value;
                next[idx(i, j, N)] = value;
            }
        }
    }

    for (int step = 0; step < steps; ++step) {
        for (int j = 1; j < N; ++j) {
            for (int i = 1; i < N; ++i) {
                next[idx(i, j, N)] =
                    (1.0 - 4.0 * r) * current[idx(i, j, N)]
                    + r * (
                        current[idx(i - 1, j, N)]
                        + current[idx(i + 1, j, N)]
                        + current[idx(i, j - 1, N)]
                        + current[idx(i, j + 1, N)]
                    );
            }
        }

        current.swap(next);
    }

    std::cout << "Case: " << case_name << "\n";
    std::cout << "N: " << N << "\n";
    std::cout << "r: " << r << "\n";
    std::cout << "Completed steps: " << steps << "\n";
    std::cout << "Corner temperature: "
              << current[idx(0, 0, N)] << "\n";
    std::cout << "Near-corner temperature: "
              << current[idx(1, 1, N)] << "\n";
    std::cout << "Center temperature: "
              << current[idx(N / 2, N / 2, N)] << "\n";


    // Case V: compare numerical and exact temperatures.
    if (case_name == "V") {
        constexpr double pi = 3.14159265358979323846;

        const double h = 1.0 / N;
        const double time = steps * r * h * h;

        double err_inf = 0.0;
        double sum_squared = 0.0;

        for (int j = 0; j <= N; ++j) {
            for (int i = 0; i <= N; ++i) {
                const double x = i * h;
                const double y = j * h;

                const double exact =
                    std::sin(pi * x) *
                    std::sin(pi * y) *
                    std::exp(-2.0 * pi * pi * time);

                const double error =
                    std::abs(current[idx(i, j, N)] - exact);

                if (error > err_inf) {
                    err_inf = error;
                }

                sum_squared += error * error;
            }
        }

        const double err_l2h = h * std::sqrt(sum_squared);

        std::cout << std::scientific;
        std::cout << "Final time: " << time << "\n";
        std::cout << "err_inf=" << err_inf << "\n";
        std::cout << "err_l2h=" << err_l2h << "\n";
    }

    return 0;
}
