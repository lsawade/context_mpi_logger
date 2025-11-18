cmake_minimum_required(VERSION 3.15)
project(context_mpi_logger LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Options
option(SPECFEM_ENABLE_BOOST_FORCE_INSTALL "Force install Boost from source" OFF)

# Find MPI
find_package(MPI REQUIRED)

# Include Boost configuration
include(/Users/lsawade/SPECFEMPP/cmake/boost.cmake)

# Add executable
add_executable(main
    src/main.cpp
    src/context.cpp
    src/mpi_wrapper.cpp
    src/logger.cpp
    src/logger_options.cpp
)

target_include_directories(main PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${MPI_CXX_INCLUDE_DIRS}
)

target_link_libraries(main PRIVATE
    ${MPI_CXX_LIBRARIES}
    boost
)

if(MPI_CXX_COMPILE_FLAGS)
    set_target_properties(main PROPERTIES
        COMPILE_FLAGS "${MPI_CXX_COMPILE_FLAGS}")
endif()

if(MPI_CXX_LINK_FLAGS)
    set_target_properties(main PROPERTIES
        LINK_FLAGS "${MPI_CXX_LINK_FLAGS}")
endif()
