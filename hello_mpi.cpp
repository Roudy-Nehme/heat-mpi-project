#include <mpi.h>
#include <iostream>

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    char hostname[MPI_MAX_PROCESSOR_NAME];
    int length;
    MPI_Get_processor_name(hostname, &length);

    std::cout << "Hello from rank " << rank
              << " of " << size
              << " on " << hostname << std::endl;

    MPI_Finalize();
    return 0;
}
