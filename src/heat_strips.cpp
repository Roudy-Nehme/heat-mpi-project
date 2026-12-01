#include <mpi.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, P;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &P);


    int N = 8;
    int steps = 20;
    double r = 0.2;
    std::string case_name = "1";
    std::string decomp = "strips";
    std::string output_path;

    try {
        for (int k = 1; k < argc; ++k) {
            std::string option = argv[k];

            if (k + 1 >= argc) {
                if (rank == 0)
                    std::cerr << "Missing value for "
                              << option << "\n";
                MPI_Finalize();
                return 1;
            }

            std::string value = argv[++k];

            if (option == "--N")
                N = std::stoi(value);
            else if (option == "--steps")
                steps = std::stoi(value);
            else if (option == "--r")
                r = std::stod(value);
            else if (option == "--case")
                case_name = value;
            else if (option == "--decomp")
                decomp = value;
            else if (option == "--out")
                output_path = value;
            else {
                if (rank == 0)
                    std::cerr << "Unknown option: "
                              << option << "\n";
                MPI_Finalize();
                return 1;
            }
        }
    } catch (const std::exception& e) {
        if (rank == 0)
            std::cerr << "Invalid argument: "
                      << e.what() << "\n";
        MPI_Finalize();
        return 1;
    }

    if (decomp != "strips" ||
        (case_name != "1" && case_name != "2" && case_name != "V") ||
        N < 2 || steps < 0 ||
        !(r > 0.0 && r <= 0.25) ||
        P > N - 1) {

        if (rank == 0)
            std::cerr << "Invalid parameters or unstable r. "
                      << "Require 0 < r <= 0.25, "
                      << "P <= N-1 and --decomp strips\n";

        MPI_Finalize();
        return 1;
    }

    // Divide N-1 interior rows as evenly as possible.
    int base = (N - 1) / P;
    int extra = (N - 1) % P;

    int owned = base + (rank < extra ? 1 : 0);
    int first = 1 + rank * base + std::min(rank, extra);

    // Owned rows plus bottom and top ghost rows.
    std::vector<double> local(
        static_cast<std::size_t>(owned + 2) * (N + 1),
        0.0
    );




    const int width = N + 1;
    constexpr double pi = 3.14159265358979323846;

    // Initialize owned rows, including left/right boundaries.
    for (int j = 1; j <= owned; ++j) {
        const int global_j = first + j - 1;

        for (int i = 0; i <= N; ++i) {
            const int k = j * width + i;

            if (i == 0 || i == N) {
                local[k] = case_name == "1" ? 1.0 : 0.0;
            } else if (case_name == "V") {
                local[k] =
                    std::sin(pi * i / N) *
                    std::sin(pi * global_j / N);
            }
        }
    }

    // Bottom/top physical boundaries.
    // Cases 1 and 2 have hot horizontal boundaries.
    if (case_name == "1" || case_name == "2") {
        if (rank == 0) {
            for (int i = 0; i <= N; ++i)
                local[i] = 1.0;
        }

        if (rank == P - 1) {
            for (int i = 0; i <= N; ++i)
                local[(owned + 1) * width + i] = 1.0;
        }
    }

    const int below = rank == 0 ? MPI_PROC_NULL : rank - 1;
    const int above = rank == P - 1 ? MPI_PROC_NULL : rank + 1;


    std::vector<double> next = local;

    double t_comm = 0.0;
    double t_comp = 0.0;

    MPI_Barrier(MPI_COMM_WORLD);
    const double total_start = MPI_Wtime();

    const double center_weight = 1.0 - 4.0 * r;
    for (int step = 0; step < steps; ++step) {
        double* field = local.data();
        MPI_Request requests[4];
        const double post_start = MPI_Wtime();
        MPI_Irecv(field + (owned + 1) * width, width, MPI_DOUBLE, above, 10,
                  MPI_COMM_WORLD, &requests[0]);
        MPI_Irecv(field, width, MPI_DOUBLE, below, 11,
                  MPI_COMM_WORLD, &requests[1]);
        MPI_Isend(field + width, width, MPI_DOUBLE, below, 10,
                  MPI_COMM_WORLD, &requests[2]);
        MPI_Isend(field + owned * width, width, MPI_DOUBLE, above, 11,
                  MPI_COMM_WORLD, &requests[3]);
        t_comm += MPI_Wtime() - post_start;

        const auto update_row = [&](int j) {
            const double* row = field + j * width;
            const double* north = row - width;
            const double* south = row + width;
            double* out = next.data() + j * width;
#ifdef _OPENMP
#pragma omp simd
#endif
            for (int i = 1; i < N; ++i) {
                out[i] = center_weight * row[i]
                    + r * (row[i - 1] + row[i + 1] + north[i] + south[i]);
            }
        };

        double start = MPI_Wtime();
        // Rows adjacent to a ghost cell are updated after the receive.
        for (int j = 2; j < owned; ++j) {
            update_row(j);
        }
        t_comp += MPI_Wtime() - start;

        start = MPI_Wtime();
        MPI_Waitall(4, requests, MPI_STATUSES_IGNORE);
        t_comm += MPI_Wtime() - start;

        start = MPI_Wtime();
        update_row(1);
        if (owned > 1) update_row(owned);
        local.swap(next);
        t_comp += MPI_Wtime() - start;
    }

    const double local_total = MPI_Wtime() - total_start;

    double max_comm = 0.0, max_comp = 0.0;

    MPI_Reduce(&t_comm, &max_comm, 1, MPI_DOUBLE,
               MPI_MAX, 0, MPI_COMM_WORLD);
    MPI_Reduce(&t_comp, &max_comp, 1, MPI_DOUBLE,
               MPI_MAX, 0, MPI_COMM_WORLD);

    double local_inf = 0.0;
    double local_sum = 0.0;

    if (case_name == "V") {
        const double h = 1.0 / N;
        const double time = steps * r * h * h;

        for (int j = 1; j <= owned; ++j) {
            const double y = (first + j - 1) * h;

            for (int i = 0; i <= N; ++i) {
                const double x = i * h;
                const double exact =
                    std::sin(pi * x) * std::sin(pi * y)
                    * std::exp(-2.0 * pi * pi * time);

                const double error =
                    std::abs(local[j * width + i] - exact);

                local_inf = std::max(local_inf, error);
                local_sum += error * error;
            }
        }
    }

    double err_inf = 0.0, global_sum = 0.0;

    if (case_name == "V") {
        MPI_Reduce(&local_inf, &err_inf, 1, MPI_DOUBLE,
                   MPI_MAX, 0, MPI_COMM_WORLD);
        MPI_Reduce(&local_sum, &global_sum, 1, MPI_DOUBLE,
                   MPI_SUM, 0, MPI_COMM_WORLD);
    }

    // Collect all owned interior rows on rank 0.
    // MPI_Gatherv supports uneven strip sizes.
    if (!output_path.empty()) {
        std::vector<int> counts;
        std::vector<int> displacements;
        std::vector<double> global;

        if (rank == 0) {
            counts.resize(P);
            displacements.resize(P);
            global.assign(
                static_cast<std::size_t>(width) * width,
                0.0
            );

            for (int p = 0; p < P; ++p) {
                int rows = base + (p < extra ? 1 : 0);
                int first_row =
                    1 + p * base + std::min(p, extra);

                counts[p] = rows * width;
                displacements[p] = first_row * width;
            }
        }

        MPI_Gatherv(
            local.data() + width,
            owned * width,
            MPI_DOUBLE,
            rank == 0 ? global.data() : nullptr,
            rank == 0 ? counts.data() : nullptr,
            rank == 0 ? displacements.data() : nullptr,
            MPI_DOUBLE,
            0,
            MPI_COMM_WORLD
        );

        int write_ok = 1;

        if (rank == 0) {
            // Restore the global physical horizontal boundaries.
            if (case_name == "1" || case_name == "2") {
                for (int i = 0; i <= N; ++i) {
                    global[i] = 1.0;
                    global[N * width + i] = 1.0;
                }
            }

            std::ofstream out(output_path, std::ios::binary);

            if (out) {
                out.write(
                    reinterpret_cast<const char*>(global.data()),
                    static_cast<std::streamsize>(
                        global.size() * sizeof(double)
                    )
                );
                out.close();
            }

            if (!out) {
                std::cerr << "Error writing binary output\n";
                write_ok = 0;
            }
        }

        MPI_Bcast(
            &write_ok, 1, MPI_INT, 0, MPI_COMM_WORLD
        );

        if (!write_ok) {
            MPI_Finalize();
            return 1;
        }
    }


    double max_total = 0.0;

    MPI_Reduce(&local_total, &max_total, 1, MPI_DOUBLE,
               MPI_MAX, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        std::cout << std::setprecision(12)
                  << "decomp=strips"
                  << " case=" << case_name
                  << " P=" << P
                  << " N=" << N
                  << " r=" << r
                  << " steps=" << steps
                  << " t_total=" << max_total
                  << " t_comp=" << max_comp
                  << " t_comm=" << max_comm;

        if (case_name == "V") {
            std::cout << " err_inf=" << err_inf
                      << " err_l2h="
                      << (std::sqrt(global_sum) / N);
        }

        std::cout << "\n";
    }

    MPI_Finalize();
    return 0;
}
