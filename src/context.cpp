#include "context.hpp"
#include "logger.hpp"
#include "mpi_wrapper.hpp"
#include <cstring>

namespace specfem {

Context::Context(int argc, char *argv[]) {
    specfem::MPI::MPI::initialize(&argc, &argv);
    Logger::initialize(this);
}

Context::Context(const std::vector<std::string> &args) {
    int argc;
    char **argv;
    setup_argc_argv(args, argc, argv);

    try {
        specfem::MPI::MPI::initialize(&argc, &argv);
        Logger::initialize(this);
    } catch (...) {
        cleanup_argc_argv(argc, argv);
        throw;
    }

    cleanup_argc_argv(argc, argv);
}

Context::~Context() {
    Logger::finalize();
    specfem::MPI::MPI::finalize();
}

void Context::setup_argc_argv(const std::vector<std::string> &args, int &argc, char **&argv) {
    argc = args.size();
    argv = new char*[argc + 1];

    for (size_t i = 0; i < args.size(); ++i) {
        const std::string &str = args[i];
        argv[i] = new char[str.length() + 1];
        std::strcpy(argv[i], str.c_str());
    }

    argv[argc] = nullptr;
}

void Context::cleanup_argc_argv(int argc, char **argv) {
    if (argv) {
        for (int i = 0; i < argc; ++i) {
            delete[] argv[i];
        }
        delete[] argv;
    }
}

} // namespace specfem
