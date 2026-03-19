cmake_minimum_required(VERSION 3.16)
project(MerkleTreeComparison VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find OpenSSL for SHA256
find_package(OpenSSL REQUIRED)

# Main executable
add_executable(tree_comparison
    src/main.cpp
    src/do_object.cpp
    src/rlp_encoder.cpp
    src/mpt_tree.cpp
    src/smpt_tree.cpp
    src/bsi_tree.cpp
    src/csv_parser.cpp
    src/utils.cpp
)

target_include_directories(tree_comparison PRIVATE 
    ${CMAKE_SOURCE_DIR}/include
    ${OPENSSL_INCLUDE_DIR}
)

target_link_libraries(tree_comparison PRIVATE 
    OpenSSL::Crypto
)

# Enable warnings
target_compile_options(tree_comparison PRIVATE -Wall -Wextra -O2)
