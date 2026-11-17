#include <mpi.h>
#include <iostream>
#include <vector>
#include <iomanip>

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size != 2) {
        if (rank == 0)
            std::cerr << "Exactly 2 processes required\n";
        MPI_Finalize();
        return 1;
    }

    if (rank == 0)
        std::cout << "bytes,repetitions,oneway_us,bandwidth_MBps\n";

    for (int bytes = 8; bytes <= 1024 * 1024; bytes *= 2) {
        std::vector<char> data(bytes, 0);

        int reps = 10;
        if (bytes > 4096) reps = 5;
        if (bytes > 1024 * 1024) reps = 3;

        if (rank == 0) std::cerr << "Testing " << bytes << " bytes" << std::endl;
        MPI_Barrier(MPI_COMM_WORLD);

        double start = MPI_Wtime();

        for (int i = 0; i < reps; ++i) {
            if (rank == 0) {
                MPI_Send(data.data(), bytes, MPI_CHAR,
                         1, 0, MPI_COMM_WORLD);
                MPI_Recv(data.data(), bytes, MPI_CHAR,
                         1, 0, MPI_COMM_WORLD,
                         MPI_STATUS_IGNORE);
            } else {
                MPI_Recv(data.data(), bytes, MPI_CHAR,
                         0, 0, MPI_COMM_WORLD,
                         MPI_STATUS_IGNORE);
                MPI_Send(data.data(), bytes, MPI_CHAR,
                         0, 0, MPI_COMM_WORLD);
            }
        }

        double elapsed = MPI_Wtime() - start;

        if (rank == 0) {
            double oneway = elapsed / (2.0 * reps);
            double bandwidth = bytes / oneway / 1e6;

            std::cout << bytes << ","
                      << reps << ","
                      << std::fixed << std::setprecision(3)
                      << oneway * 1e6 << ","
                      << bandwidth << "\n";
        }
    }

    MPI_Finalize();
    return 0;
}
