#include <mpi.h>
#include <iostream>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <vector>

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int P;
    MPI_Comm_size(MPI_COMM_WORLD, &P);

    int dims[2] = {0, 0};
    MPI_Dims_create(P, 2, dims);

    int periods[2] = {0, 0};
    MPI_Comm cart;
    MPI_Cart_create(MPI_COMM_WORLD, 2, dims,
                    periods, 0, &cart);

    int rank, coords[2];
    MPI_Comm_rank(cart, &rank);
    MPI_Cart_coords(cart, rank, 2, coords);

    int left, right, down, up;
    MPI_Cart_shift(cart, 0, 1, &left, &right);
    MPI_Cart_shift(cart, 1, 1, &down, &up);


    // First test: N=8, so there are 7 interior cells per axis.
    const int N = 8;
    const int interior = N - 1;

    // Uneven division along the x direction.
    const int base_x = interior / dims[0];
    const int extra_x = interior % dims[0];

    const int nx = base_x + (coords[0] < extra_x);
    const int first_x = 1 + coords[0] * base_x
                          + std::min(coords[0], extra_x);

    // Uneven division along the y direction.
    const int base_y = interior / dims[1];
    const int extra_y = interior % dims[1];

    const int ny = base_y + (coords[1] < extra_y);
    const int first_y = 1 + coords[1] * base_y
                          + std::min(coords[1], extra_y);

    // Two extra cells per direction for the ghost layers.
    const int width = nx + 2;
    const int height = ny + 2;

    std::vector<double> local(width * height, 0.0);


    // Fill owned cells with recognizable global coordinates.
    for (int j = 1; j <= ny; ++j)
        for (int i = 1; i <= nx; ++i)
            local[j * width + i] =
                100.0 * (first_y + j - 1) + first_x + i - 1;

    // Columns are noncontiguous in row-major storage.
    MPI_Datatype column;
    MPI_Type_vector(ny, 1, width, MPI_DOUBLE, &column);
    MPI_Type_commit(&column);

    // Exchange horizontal rows.
    MPI_Sendrecv(
        &local[width + 1], nx, MPI_DOUBLE, down, 10,
        &local[(ny + 1) * width + 1], nx, MPI_DOUBLE, up, 10,
        cart, MPI_STATUS_IGNORE);

    MPI_Sendrecv(
        &local[ny * width + 1], nx, MPI_DOUBLE, up, 11,
        &local[1], nx, MPI_DOUBLE, down, 11,
        cart, MPI_STATUS_IGNORE);

    // Exchange vertical columns using MPI_Type_vector.
    MPI_Sendrecv(
        &local[width + 1], 1, column, left, 12,
        &local[width + nx + 1], 1, column, right, 12,
        cart, MPI_STATUS_IGNORE);

    MPI_Sendrecv(
        &local[width + nx], 1, column, right, 13,
        &local[width], 1, column, left, 13,
        cart, MPI_STATUS_IGNORE);

    MPI_Type_free(&column);

    // Verify every received ghost cell.
    int local_ok = 1;

    for (int i = 1; i <= nx; ++i) {
        int x = first_x + i - 1;

        if (down != MPI_PROC_NULL &&
            local[i] != 100.0 * (first_y - 1) + x)
            local_ok = 0;

        if (up != MPI_PROC_NULL &&
            local[(ny + 1) * width + i]
                != 100.0 * (first_y + ny) + x)
            local_ok = 0;
    }

    for (int j = 1; j <= ny; ++j) {
        int y = first_y + j - 1;

        if (left != MPI_PROC_NULL &&
            local[j * width]
                != 100.0 * y + first_x - 1)
            local_ok = 0;

        if (right != MPI_PROC_NULL &&
            local[j * width + nx + 1]
                != 100.0 * y + first_x + nx)
            local_ok = 0;
    }

    int all_ok = 0;
    MPI_Allreduce(&local_ok, &all_ok, 1, MPI_INT,
                  MPI_MIN, cart);

    if (rank == 0)
        std::cout << "4-direction halo exchange: "
                  << (all_ok ? "PASSED" : "FAILED")
                  << std::endl;

    if (!all_ok) {
        MPI_Comm_free(&cart);
        MPI_Finalize();
        return 1;
    }


    // Case 1 numerical test: one FTCS heat-diffusion step.
    const double r = 0.2;
    std::vector<double> heat(local.size(), 0.0);

    // Initialize the physical boundaries to temperature 1.
    for (int j = 0; j < height; ++j) {
        for (int i = 0; i < width; ++i) {
            int x = first_x + i - 1;
            int y = first_y + j - 1;

            if (x == 0 || x == N || y == 0 || y == N)
                heat[j * width + i] = 1.0;
        }
    }

    MPI_Datatype heat_column;
    MPI_Type_vector(ny, 1, width, MPI_DOUBLE, &heat_column);
    MPI_Type_commit(&heat_column);

    // Exchange temperature ghost rows.
    MPI_Sendrecv(
        &heat[width + 1], nx, MPI_DOUBLE, down, 20,
        &heat[(ny + 1) * width + 1], nx, MPI_DOUBLE, up, 20,
        cart, MPI_STATUS_IGNORE);

    MPI_Sendrecv(
        &heat[ny * width + 1], nx, MPI_DOUBLE, up, 21,
        &heat[1], nx, MPI_DOUBLE, down, 21,
        cart, MPI_STATUS_IGNORE);

    // Exchange temperature ghost columns.
    MPI_Sendrecv(
        &heat[width + 1], 1, heat_column, left, 22,
        &heat[width + nx + 1], 1, heat_column, right, 22,
        cart, MPI_STATUS_IGNORE);

    MPI_Sendrecv(
        &heat[width + nx], 1, heat_column, right, 23,
        &heat[width], 1, heat_column, left, 23,
        cart, MPI_STATUS_IGNORE);

    MPI_Type_free(&heat_column);

    std::vector<double> updated = heat;
    int numerical_ok = 1;

    for (int j = 1; j <= ny; ++j) {
        for (int i = 1; i <= nx; ++i) {
            int k = j * width + i;

            updated[k] =
                (1.0 - 4.0 * r) * heat[k]
                + r * (heat[k - 1] + heat[k + 1]
                     + heat[k - width] + heat[k + width]);

            int x = first_x + i - 1;
            int y = first_y + j - 1;

            int touching = (x == 1 || x == N - 1)
                         + (y == 1 || y == N - 1);

            double expected = r * touching;

            if (std::abs(updated[k] - expected) > 1e-12)
                numerical_ok = 0;
        }
    }

    int numerical_passed = 0;

    MPI_Allreduce(&numerical_ok, &numerical_passed,
                  1, MPI_INT, MPI_MIN, cart);

    if (rank == 0)
        std::cout << "Case 1 numerical test: "
                  << (numerical_passed ? "PASSED" : "FAILED")
                  << " corner=" << updated[width + 1]
                  << std::endl;

    if (!numerical_passed) {
        MPI_Comm_free(&cart);
        MPI_Finalize();
        return 1;
    }


    // Continue the numerical test to 20 steps.
    heat.swap(updated);

    MPI_Datatype repeat_column;
    MPI_Type_vector(ny, 1, width, MPI_DOUBLE, &repeat_column);
    MPI_Type_commit(&repeat_column);

    for (int step = 1; step < 20; ++step) {

        // Exchange bottom and top rows.
        MPI_Sendrecv(
            &heat[width + 1], nx, MPI_DOUBLE, down, 20,
            &heat[(ny + 1) * width + 1], nx, MPI_DOUBLE, up, 20,
            cart, MPI_STATUS_IGNORE);

        MPI_Sendrecv(
            &heat[ny * width + 1], nx, MPI_DOUBLE, up, 21,
            &heat[1], nx, MPI_DOUBLE, down, 21,
            cart, MPI_STATUS_IGNORE);

        // Exchange left and right columns.
        MPI_Sendrecv(
            &heat[width + 1], 1, repeat_column, left, 22,
            &heat[width + nx + 1], 1, repeat_column, right, 22,
            cart, MPI_STATUS_IGNORE);

        MPI_Sendrecv(
            &heat[width + nx], 1, repeat_column, right, 23,
            &heat[width], 1, repeat_column, left, 23,
            cart, MPI_STATUS_IGNORE);

        // Update every owned interior cell.
        for (int j = 1; j <= ny; ++j) {
            for (int i = 1; i <= nx; ++i) {
                const int k = j * width + i;

                updated[k] =
                    (1.0 - 4.0 * r) * heat[k]
                    + r * (heat[k - 1] + heat[k + 1]
                         + heat[k - width] + heat[k + width]);
            }
        }

        heat.swap(updated);
    }

    MPI_Type_free(&repeat_column);

    if (rank == 0) {
        const double corner = heat[width + 1];
        const bool passed = std::abs(corner - 0.933656) < 1e-6;

        std::cout << "Case 1 after 20 steps: "
                  << (passed ? "PASSED" : "FAILED")
                  << " corner=" << corner << std::endl;
    }


    // Gather completed rectangular blocks on rank 0.
    // Pack owned cells only, excluding ghost layers.
    std::vector<double> packed(nx * ny);

    for (int j = 0; j < ny; ++j)
        for (int i = 0; i < nx; ++i)
            packed[j * nx + i] =
                heat[(j + 1) * width + (i + 1)];

    int info[4] = {first_x, first_y, nx, ny};
    std::vector<int> metadata;

    if (rank == 0)
        metadata.resize(4 * P);

    MPI_Gather(
        info, 4, MPI_INT,
        rank == 0 ? metadata.data() : nullptr,
        4, MPI_INT, 0, cart);

    std::vector<int> counts, offsets;
    std::vector<double> gathered;

    if (rank == 0) {
        counts.resize(P);
        offsets.resize(P);

        int total = 0;
        for (int p = 0; p < P; ++p) {
            int k = 4 * p;
            counts[p] = metadata[k + 2] * metadata[k + 3];
            offsets[p] = total;
            total += counts[p];
        }

        gathered.resize(total);
    }

    MPI_Gatherv(
        packed.data(), nx * ny, MPI_DOUBLE,
        rank == 0 ? gathered.data() : nullptr,
        rank == 0 ? counts.data() : nullptr,
        rank == 0 ? offsets.data() : nullptr,
        MPI_DOUBLE, 0, cart);

    int write_ok = 1;

    if (rank == 0) {
        std::vector<double> global((N + 1) * (N + 1), 0.0);

        // Case 1: all four physical boundaries equal 1.
        for (int i = 0; i <= N; ++i) {
            global[i] = 1.0;
            global[N * (N + 1) + i] = 1.0;
        }

        for (int j = 0; j <= N; ++j) {
            global[j * (N + 1)] = 1.0;
            global[j * (N + 1) + N] = 1.0;
        }

        // Place every received rectangular block.
        for (int p = 0; p < P; ++p) {
            int k = 4 * p;
            int x0 = metadata[k];
            int y0 = metadata[k + 1];
            int bx = metadata[k + 2];
            int by = metadata[k + 3];

            for (int j = 0; j < by; ++j)
                for (int i = 0; i < bx; ++i)
                    global[(y0 + j) * (N + 1) + x0 + i] =
                        gathered[offsets[p] + j * bx + i];
        }

        std::ofstream out("/tmp/blocks_case1.bin",
                          std::ios::binary);

        if (out) {
            out.write(
                reinterpret_cast<const char*>(global.data()),
                global.size() * sizeof(double));
            out.close();
        }

        if (!out) {
            std::cerr << "Failed to write block grid\n";
            write_ok = 0;
        } else {
            std::cout << "Block grid saved successfully\n";
        }
    }

    MPI_Bcast(&write_ok, 1, MPI_INT, 0, cart);

    if (!write_ok) {
        MPI_Comm_free(&cart);
        MPI_Finalize();
        return 1;
    }

    if (rank == 0)
        std::cout << "Process grid: "
                  << dims[0] << " x " << dims[1]
                  << std::endl;

    for (int p = 0; p < P; ++p) {
        MPI_Barrier(cart);
        if (rank == p)
            std::cout << "Rank " << rank
                      << " coords=(" << coords[0]
                      << "," << coords[1] << ")"
                      << " L=" << left
                      << " R=" << right
                      << " D=" << down
                      << " U=" << up
                      << " x=" << first_x
                      << ".." << first_x + nx - 1
                      << " y=" << first_y
                      << ".." << first_y + ny - 1
                      << " local=" << width << "x" << height
                      << " cells=" << local.size()
                      << std::endl;
    }

    MPI_Comm_free(&cart);
    MPI_Finalize();
    return 0;
}
