cmake_minimum_required(VERSION 3.15)
project(context_mpi_logger LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Options
option(SPECFEM_ENABLE_PER_RANK_STDOUT "Enable all ranks to print to stdout (for debugging)" OFF)

# Find MPI
find_package(MPI REQUIRED)

# Add executable
add_executable(main
    src/main.cpp
    src/context.cpp
    src/mpi_wrapper.cpp
    src/logger.cpp
)

target_include_directories(main PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${MPI_CXX_INCLUDE_DIRS}
)

# Add compile definitions
if(SPECFEM_ENABLE_PER_RANK_STDOUT)
    target_compile_definitions(main PRIVATE SPECFEM_ENABLE_PER_RANK_STDOUT)
endif()

target_link_libraries(main PRIVATE
    ${MPI_CXX_LIBRARIES}
)

if(MPI_CXX_COMPILE_FLAGS)
    set_target_properties(main PROPERTIES
        COMPILE_FLAGS "${MPI_CXX_COMPILE_FLAGS}")
endif()

if(MPI_CXX_LINK_FLAGS)
    set_target_properties(main PROPERTIES
        LINK_FLAGS "${MPI_CXX_LINK_FLAGS}")
endif()
