#include "mpi_wrapper.hpp"

namespace specfem {
namespace MPI {

int MPI::rank = -1;
int MPI::size = -1;

void MPI::initialize(int* argc, char*** argv) {
    int initialized;
    MPI_Initialized(&initialized);

    if (!initialized) {
        MPI_Init(argc, argv);
    }

    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
}

void MPI::finalize() {
    int finalized;
    MPI_Finalized(&finalized);

    if (!finalized) {
        MPI_Finalize();
    }

    rank = -1;
    size = -1;
}

} // namespace MPI
} // namespace specfem
