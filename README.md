# Context MPI Logger

A simplified CMake project based on SPECFEM++ context management with an MPI-aware logger.

## Overview

This project demonstrates:
- RAII-based MPI initialization and cleanup using `ContextGuard`
- Static logger methods that access MPI through a context reference
- Clean separation between MPI management and logging functionality

## Architecture

- **Context/ContextGuard**: Manages MPI lifecycle (adapted from SPECFEM++)
- **MPI Wrapper**: Simplified MPI interface
- **Logger**: Static logging methods with MPI awareness

## Building

```bash
mkdir build
cd build
cmake ..
make
```

## Running

Single process:
```bash
./main
```

Multiple processes:
```bash
mpirun -np 4 ./main
```

## Usage Example

```cpp
int main(int argc, char *argv[]) {
    // Create context guard (initializes MPI)
    specfem::ContextGuard guard(argc, argv);
    
    // Initialize logger with guard reference
    specfem::Logger::initialize(&guard);
    
    // Use logger
    specfem::Logger::info("Hello from MPI!");
    specfem::Logger::log_all_ranks("Message from each rank");
    
    // Guard destructor automatically cleans up MPI
    return 0;
}
```

## Features

- **Automatic MPI Management**: RAII pattern ensures proper initialization/finalization
- **Flexible Logging**: Log from specific ranks, all ranks, or just the main process
- **Thread-safe**: Static logger design works with MPI context
- **Timestamped Messages**: All log messages include timestamps with millisecond precision
- **Multiple Log Levels**: INFO, DEBUG, WARNING, ERROR
