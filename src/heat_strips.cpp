#include <mpi.h>
#include <algorithm>
#include <cmath>
#include <fstream>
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
    int last = first + owned - 1;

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

    for (int step = 0; step < steps; ++step) {
        double start_time = MPI_Wtime();

        // Send the bottom owned row down; receive the top ghost.
        MPI_Sendrecv(
            local.data() + width, width, MPI_DOUBLE, below, 10,
            local.data() + (owned + 1) * width,
            width, MPI_DOUBLE, above, 10,
            MPI_COMM_WORLD, MPI_STATUS_IGNORE
        );

        // Send the top owned row up; receive the bottom ghost.
        MPI_Sendrecv(
            local.data() + owned * width,
            width, MPI_DOUBLE, above, 11,
            local.data(), width, MPI_DOUBLE, below, 11,
            MPI_COMM_WORLD, MPI_STATUS_IGNORE
        );

        t_comm += MPI_Wtime() - start_time;

        start_time = MPI_Wtime();

        for (int j = 1; j <= owned; ++j) {
            for (int i = 1; i < N; ++i) {
                const int k = j * width + i;

                next[k] =
                    (1.0 - 4.0 * r) * local[k]
                    + r * (
                        local[k - 1] + local[k + 1]
                        + local[k - width] + local[k + width]
                    );
            }
        }

        local.swap(next);
        t_comp += MPI_Wtime() - start_time;
    }

    double max_comm = 0.0;
    double max_comp = 0.0;

    MPI_Reduce(&t_comm, &max_comm, 1, MPI_DOUBLE,
               MPI_MAX, 0, MPI_COMM_WORLD);

    MPI_Reduce(&t_comp, &max_comp, 1, MPI_DOUBLE,
               MPI_MAX, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        std::cout << "Case " << case_name << " after " << steps
                  << " MPI time steps\n";
        std::cout << "Near-corner temperature: "
                  << local[width + 1] << "\n";
        std::cout << "max_t_comm=" << max_comm
                  << " max_t_comp=" << max_comp << "\n";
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
            } else {
                std::cout << "Binary grid saved: "
                          << output_path << "\n";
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

    int info[4] = {rank, first, last, owned};
    std::vector<int> all_info;

    if (rank == 0)
        all_info.resize(4 * P);

    MPI_Gather(info, 4, MPI_INT,
               rank == 0 ? all_info.data() : nullptr,
               4, MPI_INT, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        std::cout << "N=" << N << " P=" << P << "\n";

        for (int p = 0; p < P; ++p) {
            int k = 4 * p;
            std::cout << "Rank " << all_info[k]
                      << ": rows " << all_info[k + 1]
                      << ".." << all_info[k + 2]
                      << " owned=" << all_info[k + 3]
                      << " plus 2 ghost rows\n";
        }
    }

    MPI_Finalize();
    return 0;
}
