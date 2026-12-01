#include <mpi.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include <exception>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <string>

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, P;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &P);

    int N = 8;
    int steps = 20;
    double r = 0.2;
    std::string case_name = "1";
    std::string decomp = "blocks";
    std::string output_path;

    try {
        for (int k = 1; k < argc; ++k) {
            std::string option = argv[k];

            if (k + 1 >= argc)
                throw std::runtime_error("Missing option value");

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
            else
                throw std::runtime_error("Unknown option: " + option);
        }
    } catch (const std::exception& e) {
        if (rank == 0)
            std::cerr << "Argument error: " << e.what() << "\n";
        MPI_Finalize();
        return 1;
    }

    if (decomp != "blocks" || N < 2 || steps < 0 ||
        !(r > 0.0 && r <= 0.25) ||
        (case_name != "1" && case_name != "2" &&
         case_name != "V")) {
        if (rank == 0)
            std::cerr << "Invalid block solver parameters\n";
        MPI_Finalize();
        return 1;
    }

    int dims[2] = {0, 0};
    MPI_Dims_create(P, 2, dims);

    if (dims[0] > N - 1 || dims[1] > N - 1) {
        if (rank == 0)
            std::cerr << "Too many processes for this grid\n";
        MPI_Finalize();
        return 1;
    }

    int periods[2] = {0, 0};
    MPI_Comm cart;

    MPI_Cart_create(MPI_COMM_WORLD, 2, dims,
                    periods, 0, &cart);

    int cart_rank, coords[2];
    MPI_Comm_rank(cart, &cart_rank);
    MPI_Cart_coords(cart, cart_rank, 2, coords);

    int base_x = (N - 1) / dims[0];
    int extra_x = (N - 1) % dims[0];
    int nx = base_x + (coords[0] < extra_x);
    int first_x = 1 + coords[0] * base_x
                    + std::min(coords[0], extra_x);

    int base_y = (N - 1) / dims[1];
    int extra_y = (N - 1) % dims[1];
    int ny = base_y + (coords[1] < extra_y);
    int first_y = 1 + coords[1] * base_y
                    + std::min(coords[1], extra_y);


    // Initialize block temperatures, including physical ghosts.
    const int width = nx + 2;
    const int height = ny + 2;
    const double pi = 3.14159265358979323846;

    std::vector<double> current(width * height, 0.0);

    for (int j = 0; j < height; ++j) {
        const int gy = first_y + j - 1;

        for (int i = 0; i < width; ++i) {
            const int gx = first_x + i - 1;
            const int k = j * width + i;

            const bool horizontal = (gy == 0 || gy == N);
            const bool vertical = (gx == 0 || gx == N);
            const bool owned =
                (i >= 1 && i <= nx && j >= 1 && j <= ny);

            if (horizontal || vertical) {
                if (case_name == "1" ||
                    (case_name == "2" && horizontal))
                    current[k] = 1.0;
            } else if (owned && case_name == "V") {
                current[k] =
                    std::sin(pi * gx / N) *
                    std::sin(pi * gy / N);
            }
        }
    }

    // Check three representative values on rank 0.
    int local_ok = 1;

    if (cart_rank == 0) {
        const double corner = current[width + 1];
        const double bottom = current[1];
        const double left = current[width];

        const double expected_corner =
            case_name == "V"
            ? std::sin(pi / N) * std::sin(pi / N)
            : 0.0;

        const double expected_bottom =
            case_name == "V" ? 0.0 : 1.0;

        const double expected_left =
            case_name == "1" ? 1.0 : 0.0;

        if (std::abs(corner - expected_corner) > 1e-12 ||
            bottom != expected_bottom ||
            left != expected_left)
            local_ok = 0;

        std::cout << "Case " << case_name
                  << " initialization:"
                  << " corner=" << corner
                  << " bottom=" << bottom
                  << " left=" << left
                  << std::endl;
    }

    int all_ok = 0;
    MPI_Allreduce(&local_ok, &all_ok, 1,
                  MPI_INT, MPI_MIN, cart);

    if (cart_rank == 0)
        std::cout << "Initialization: "
                  << (all_ok ? "PASSED" : "FAILED")
                  << std::endl;

    if (!all_ok) {
        MPI_Comm_free(&cart);
        MPI_Finalize();
        return 1;
    }


    // Configurable halo exchange.
    int left, right, down, up;

    MPI_Cart_shift(cart, 0, 1, &left, &right);
    MPI_Cart_shift(cart, 1, 1, &down, &up);

    MPI_Datatype column;
    MPI_Type_vector(ny, 1, width, MPI_DOUBLE, &column);
    MPI_Type_commit(&column);

    // Exchange bottom and top rows.
    MPI_Sendrecv(
        &current[width + 1], nx, MPI_DOUBLE, down, 30,
        &current[(ny + 1) * width + 1],
        nx, MPI_DOUBLE, up, 30,
        cart, MPI_STATUS_IGNORE);

    MPI_Sendrecv(
        &current[ny * width + 1], nx, MPI_DOUBLE, up, 31,
        &current[1], nx, MPI_DOUBLE, down, 31,
        cart, MPI_STATUS_IGNORE);

    // Exchange left and right columns.
    MPI_Sendrecv(
        &current[width + 1], 1, column, left, 32,
        &current[width + nx + 1], 1, column, right, 32,
        cart, MPI_STATUS_IGNORE);

    MPI_Sendrecv(
        &current[width + nx], 1, column, right, 33,
        &current[width], 1, column, left, 33,
        cart, MPI_STATUS_IGNORE);

    MPI_Type_free(&column);

    // Verify received ghost values against initial conditions.
    auto expected = [&](int gx, int gy) {
        if (case_name == "V")
            return std::sin(pi * gx / N) *
                   std::sin(pi * gy / N);
        return 0.0;
    };

    int halo_ok = 1;

    for (int i = 1; i <= nx; ++i) {
        int gx = first_x + i - 1;

        if (down != MPI_PROC_NULL &&
            std::abs(current[i] -
                     expected(gx, first_y - 1)) > 1e-12)
            halo_ok = 0;

        if (up != MPI_PROC_NULL &&
            std::abs(current[(ny + 1) * width + i] -
                     expected(gx, first_y + ny)) > 1e-12)
            halo_ok = 0;
    }

    for (int j = 1; j <= ny; ++j) {
        int gy = first_y + j - 1;

        if (left != MPI_PROC_NULL &&
            std::abs(current[j * width] -
                     expected(first_x - 1, gy)) > 1e-12)
            halo_ok = 0;

        if (right != MPI_PROC_NULL &&
            std::abs(current[j * width + nx + 1] -
                     expected(first_x + nx, gy)) > 1e-12)
            halo_ok = 0;
    }

    int halo_passed = 0;

    MPI_Allreduce(&halo_ok, &halo_passed, 1,
                  MPI_INT, MPI_MIN, cart);

    if (cart_rank == 0)
        std::cout << "Halo exchange: "
                  << (halo_passed ? "PASSED" : "FAILED")
                  << std::endl;

    if (!halo_passed) {
        MPI_Comm_free(&cart);
        MPI_Finalize();
        return 1;
    }


    // Multi-step heat diffusion using double buffering.
    std::vector<double> next = current;

    MPI_Datatype step_column;
    MPI_Type_vector(ny, 1, width, MPI_DOUBLE, &step_column);
    MPI_Type_commit(&step_column);

    double t_comm = 0.0;
    double t_comp = 0.0;

    MPI_Barrier(cart);
    const double total_start = MPI_Wtime();

    const double center_weight = 1.0 - 4.0 * r;
    for (int step = 0; step < steps; ++step) {
        double* field = current.data();
        MPI_Request requests[8];
        const double post_start = MPI_Wtime();
        MPI_Irecv(field + (ny + 1) * width + 1, nx, MPI_DOUBLE, up, 40, cart, &requests[0]);
        MPI_Irecv(field + 1, nx, MPI_DOUBLE, down, 41, cart, &requests[1]);
        MPI_Irecv(field + width + nx + 1, 1, step_column, right, 42, cart, &requests[2]);
        MPI_Irecv(field + width, 1, step_column, left, 43, cart, &requests[3]);
        MPI_Isend(field + width + 1, nx, MPI_DOUBLE, down, 40, cart, &requests[4]);
        MPI_Isend(field + ny * width + 1, nx, MPI_DOUBLE, up, 41, cart, &requests[5]);
        MPI_Isend(field + width + 1, 1, step_column, left, 42, cart, &requests[6]);
        MPI_Isend(field + width + nx, 1, step_column, right, 43, cart, &requests[7]);
        t_comm += MPI_Wtime() - post_start;

        const auto update = [&](int j, int first, int last) {
            const double* row = field + j * width;
            const double* north = row - width;
            const double* south = row + width;
            double* out = next.data() + j * width;
#ifdef _OPENMP
#pragma omp simd
#endif
            for (int i = first; i <= last; ++i) {
                out[i] = center_weight * row[i]
                    + r * (row[i - 1] + row[i + 1] + north[i] + south[i]);
            }
        };

        double start = MPI_Wtime();
        // The strict interior never reads an incoming ghost cell.
        for (int j = 2; j < ny; ++j) {
            update(j, 2, nx - 1);
        }
        t_comp += MPI_Wtime() - start;

        start = MPI_Wtime();
        MPI_Waitall(8, requests, MPI_STATUSES_IGNORE);
        t_comm += MPI_Wtime() - start;

        start = MPI_Wtime();
        update(1, 1, nx);
        if (ny > 1) update(ny, 1, nx);
        for (int j = 2; j < ny; ++j) {
            update(j, 1, 1);
            if (nx > 1) update(j, nx, nx);
        }
        current.swap(next);
        t_comp += MPI_Wtime() - start;
    }

    const double t_total = MPI_Wtime() - total_start;

    MPI_Type_free(&step_column);

    double timings[3] = {t_total, t_comp, t_comm};
    double max_timings[3] = {0.0, 0.0, 0.0};

    MPI_Reduce(timings, max_timings, 3, MPI_DOUBLE,
               MPI_MAX, 0, cart);


    // Case V: compare with the analytical heat solution.
    double local_err_inf = 0.0;
    double local_err_sq = 0.0;
    double err_inf = 0.0;
    double global_err_sq = 0.0;

    const double h = 1.0 / N;

    if (case_name == "V") {
        const double T = steps * r * h * h;
        const double decay = std::exp(-2.0 * pi * pi * T);

        for (int j = 1; j <= ny; ++j) {
            const double y = (first_y + j - 1) * h;

            for (int i = 1; i <= nx; ++i) {
                const double x = (first_x + i - 1) * h;

                const double exact =
                    std::sin(pi * x) * std::sin(pi * y)
                    * decay;

                const double error = std::abs(
                    current[j * width + i] - exact
                );

                local_err_inf = std::max(local_err_inf, error);
                local_err_sq += error * error;
            }
        }

        MPI_Reduce(
            &local_err_inf, &err_inf, 1,
            MPI_DOUBLE, MPI_MAX, 0, cart);

        MPI_Reduce(
            &local_err_sq, &global_err_sq, 1,
            MPI_DOUBLE, MPI_SUM, 0, cart);
    }

    if (cart_rank == 0) {
        std::cout << std::setprecision(12)
                  << "decomp=blocks"
                  << " case=" << case_name
                  << " P=" << P
                  << " N=" << N
                  << " r=" << r
                  << " steps=" << steps
                  << " t_total=" << max_timings[0]
                  << " t_comp=" << max_timings[1]
                  << " t_comm=" << max_timings[2];

        if (case_name == "V") {
            std::cout << " err_inf=" << err_inf
                      << " err_l2h="
                      << h * std::sqrt(global_err_sq);
        }

        std::cout << std::endl;
    }

    if (cart_rank == 0) {
        const double corner = current[width + 1];

        std::cout << "Case " << case_name
                  << " after " << steps
                  << " steps: corner=" << corner
                  << std::endl;
    }


    // Gather rectangular blocks, excluding ghost cells.
    if (!output_path.empty()) {
        std::vector<double> packed(nx * ny);

        for (int j = 0; j < ny; ++j)
            for (int i = 0; i < nx; ++i)
                packed[j * nx + i] =
                    current[(j + 1) * width + i + 1];

        int info[4] = {first_x, first_y, nx, ny};
        std::vector<int> metadata, counts, offsets;

        if (cart_rank == 0)
            metadata.resize(4 * P);

        MPI_Gather(
            info, 4, MPI_INT,
            cart_rank == 0 ? metadata.data() : nullptr,
            4, MPI_INT, 0, cart);

        std::vector<double> gathered;

        if (cart_rank == 0) {
            counts.resize(P);
            offsets.resize(P);

            int total = 0;
            for (int p = 0; p < P; ++p) {
                counts[p] = metadata[4 * p + 2]
                          * metadata[4 * p + 3];
                offsets[p] = total;
                total += counts[p];
            }

            gathered.resize(total);
        }

        MPI_Gatherv(
            packed.data(), nx * ny, MPI_DOUBLE,
            cart_rank == 0 ? gathered.data() : nullptr,
            cart_rank == 0 ? counts.data() : nullptr,
            cart_rank == 0 ? offsets.data() : nullptr,
            MPI_DOUBLE, 0, cart);

        int write_ok = 1;

        if (cart_rank == 0) {
            const int stride = N + 1;
            std::vector<double> global(
                static_cast<std::size_t>(stride) * stride, 0.0);

            // Cases 1 and 2: hot horizontal boundaries.
            if (case_name == "1" || case_name == "2") {
                for (int i = 0; i <= N; ++i) {
                    global[i] = 1.0;
                    global[N * stride + i] = 1.0;
                }
            }

            // Case 1: hot vertical boundaries too.
            if (case_name == "1") {
                for (int j = 0; j <= N; ++j) {
                    global[j * stride] = 1.0;
                    global[j * stride + N] = 1.0;
                }
            }

            // Place each rectangular block in the global grid.
            for (int p = 0; p < P; ++p) {
                int x0 = metadata[4 * p];
                int y0 = metadata[4 * p + 1];
                int bx = metadata[4 * p + 2];
                int by = metadata[4 * p + 3];

                for (int j = 0; j < by; ++j)
                    for (int i = 0; i < bx; ++i)
                        global[(y0 + j) * stride + x0 + i] =
                            gathered[offsets[p] + j * bx + i];
            }

            std::ofstream out(output_path, std::ios::binary);

            if (out) {
                out.write(
                    reinterpret_cast<const char*>(global.data()),
                    static_cast<std::streamsize>(
                        global.size() * sizeof(double)));
                out.close();
            }

            if (!out) {
                std::cerr << "Binary output failed\n";
                write_ok = 0;
            } else {
                std::cout << "Block grid saved: "
                          << output_path << "\n";
            }
        }

        MPI_Bcast(&write_ok, 1, MPI_INT, 0, cart);

        if (!write_ok) {
            MPI_Comm_free(&cart);
            MPI_Finalize();
            return 1;
        }
    }

    if (cart_rank == 0)
        std::cout << "Block configuration: N=" << N
                  << " P=" << P
                  << " grid=" << dims[0] << "x" << dims[1]
                  << " case=" << case_name
                  << " r=" << r
                  << " steps=" << steps << "\n";

    for (int p = 0; p < P; ++p) {
        MPI_Barrier(cart);

        if (cart_rank == p)
            std::cout << "Rank " << cart_rank
                      << " x=" << first_x
                      << ".." << first_x + nx - 1
                      << " y=" << first_y
                      << ".." << first_y + ny - 1
                      << std::endl;
    }

    MPI_Comm_free(&cart);
    MPI_Finalize();
    return 0;
}
