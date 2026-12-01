#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#ifdef _OPENMP
#include <cstdlib>
#endif

std::size_t idx(int i, int j, int N) {
    return static_cast<std::size_t>(j) * (N + 1) + i;
}

int main(int argc, char* argv[]) {
    int N = 8;
    double r = 0.2;
    int steps = 20;
    std::string case_name = "1";
    std::string decomp = "serial";
    std::string output_path;

    // Read command-line options.
    try {
        for (int k = 1; k < argc; ++k) {
            std::string option = argv[k];

            if (k + 1 >= argc) {
                std::cerr << "Missing value for " << option << "\n";
                return 1;
            }

            if (option == "--decomp") {
                decomp = argv[++k];
            } else if (option == "--out") {
                output_path = argv[++k];
            } else if (option == "--case") {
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
    if (decomp != "serial") {
        std::cerr << "Error: only --decomp serial is supported in Part 1\n";
        return 1;
    }

    if (case_name != "1" && case_name != "2" && case_name != "V") {
        std::cerr << "Error: supported cases are 1, 2 and V\n";
        return 1;
    }

    if (N < 2 || steps < 0) {
        std::cerr << "Error: N must be >= 2 and steps >= 0\n";
        return 1;
    }

#ifndef HEAT_STABILITY_EXPERIMENT
    if (!(r > 0.0 && r <= 0.25)) {
        std::cerr << "Error: unstable r. Require 0 < r <= 0.25\n";
        return 1;
    }
#else
    if (!(r > 0.0) || !std::isfinite(r)) {
        std::cerr << "Error: r must be positive and finite\n";
        return 1;
    }
    if (r > 0.25) {
        std::cerr << "Warning: unstable time step enabled for Task 6.7\n";
    }
#endif

    const auto total_start = std::chrono::steady_clock::now();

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

    const auto t_start = std::chrono::steady_clock::now();

    const std::size_t stride = static_cast<std::size_t>(N) + 1;
    const double center_weight = 1.0 - 4.0 * r;
    double* const first = current.data();
    double* const second = next.data();
#ifdef _OPENMP
    // Preserve the one-thread baseline unless the caller explicitly requests OpenMP.
    const bool use_threads = std::getenv("OMP_NUM_THREADS") != nullptr && N >= 128;
#pragma omp parallel if(use_threads)
#endif
    {
        for (int step = 0; step < steps; ++step) {
            // Every thread selects the same buffers. The worksharing barrier
            // finishes all destination rows before the next step reads them.
            const double* source = step % 2 == 0 ? first : second;
            double* destination = step % 2 == 0 ? second : first;
#ifdef _OPENMP
#pragma omp for schedule(static)
#endif
            for (int j = 1; j < N; ++j) {
                const auto offset = static_cast<std::size_t>(j) * stride;
                const double* row = source + offset;
                const double* north = row - stride;
                const double* south = row + stride;
                double* output = destination + offset;
#ifdef _OPENMP
#pragma omp simd
#endif
                for (int i = 1; i < N; ++i) {
                    output[i] = center_weight * row[i]
                        + r * (row[i - 1] + row[i + 1] + north[i] + south[i]);
                }
            }
        }
    }
    if (steps % 2 != 0) {
        current.swap(next);
    }

    const auto t_stop = std::chrono::steady_clock::now();
    const double elapsed_seconds =
        std::chrono::duration<double>(t_stop - t_start).count();

    double err_inf = 0.0;
    double err_l2h = 0.0;

    // Case V: compare numerical and exact temperatures.
    if (case_name == "V") {
        constexpr double pi = 3.14159265358979323846;

        const double h = 1.0 / N;
        const double time = steps * r * h * h;

        err_inf = 0.0;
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

        err_l2h = h * std::sqrt(sum_squared);

    }


    // Write the entire final grid as raw little-endian doubles.
    if (!output_path.empty()) {
        static_assert(sizeof(double) == 8 &&
                      std::numeric_limits<double>::is_iec559,
                      "Binary output requires IEEE 754 64-bit doubles");

        const std::uint16_t endian_test = 1;
        if (*reinterpret_cast<const unsigned char*>(&endian_test) != 1) {
            std::cerr << "Error: little-endian system required\n";
            return 1;
        }

        std::ofstream output(output_path, std::ios::binary);
        if (!output) {
            std::cerr << "Error: cannot open output file\n";
            return 1;
        }

        output.write(
            reinterpret_cast<const char*>(current.data()),
            static_cast<std::streamsize>(
                current.size() * sizeof(double)
            )
        );

        output.close();

        if (!output) {
            std::cerr << "Error: failed to write output file\n";
            return 1;
        }
    }


    const auto total_stop = std::chrono::steady_clock::now();
    const double total_seconds =
        std::chrono::duration<double>(total_stop - total_start).count();

    std::cout << std::setprecision(12)
              << "decomp=" << decomp
              << " case=" << case_name
              << " P=1"
              << " N=" << N
              << " r=" << r
              << " steps=" << steps
              << " t_total=" << total_seconds
              << " t_comp=" << elapsed_seconds
              << " t_comm=0";

    if (case_name == "V") {
        std::cout << " err_inf=" << err_inf
                  << " err_l2h=" << err_l2h;
    }

    std::cout << "\n";

    return 0;
}
