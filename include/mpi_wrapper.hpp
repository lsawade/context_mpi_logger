#pragma once

#include <mpi.h>
#include <iostream>
#include <cstdlib>

namespace specfem {

class Context;

namespace MPI {

class MPI {
public:
    static int rank;
    static int size;

    static void sync() {
        check_context();
        MPI_Barrier(MPI_COMM_WORLD);
    }

private:
    MPI() = default;
    ~MPI() = default;
    MPI(const MPI&) = delete;
    MPI& operator=(const MPI&) = delete;

    static void initialize(int* argc, char*** argv);
    static void finalize();

    static void check_context() {
        if (rank == -1 || size == -1) {
            std::cerr << "ERROR: MPI used outside Context scope" << std::endl;
            std::exit(1);
        }
    }

    friend class specfem::Context;
};

} // namespace MPI
} // namespace specfem
