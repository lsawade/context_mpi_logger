#pragma once

#include <string>
#include <vector>

namespace specfem {

class Logger;

/**
 * @brief RAII wrapper for MPI initialization and logging
 * 
 * Context manages MPI lifecycle and Logger initialization/finalization.
 * Create one Context instance at the start of main() - it will automatically
 * initialize MPI and Logger, and clean them up when it goes out of scope.
 * 
 * Usage:
 * @code
 * int main(int argc, char* argv[]) {
 *     specfem::Context context(argc, argv);
 *     // MPI and Logger are now ready
 *     specfem::Logger::log("Hello!");
 *     // Automatic cleanup on scope exit
 * }
 * @endcode
 */
class Context {
public:
    /**
     * @brief Construct Context with command line arguments
     * 
     * Initializes MPI and Logger.
     * 
     * @param argc Command line argument count
     * @param argv Command line arguments
     */
    Context(int argc, char *argv[]);
    
    /**
     * @brief Construct Context with argument vector
     * 
     * Initializes MPI and Logger.
     * 
     * @param args Vector of command line arguments
     */
    explicit Context(const std::vector<std::string> &args);
    
    /**
     * @brief Destructor - finalizes Logger and MPI
     */
    ~Context();

    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;
    Context(Context&&) = delete;
    Context& operator=(Context&&) = delete;

private:
    static void setup_argc_argv(const std::vector<std::string> &args, int &argc, char **&argv);
    static void cleanup_argc_argv(int argc, char **argv);
};

} // namespace specfem
