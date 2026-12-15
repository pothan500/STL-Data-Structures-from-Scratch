cmake_minimum_required(VERSION 3.16)
project(DataStructuresImplementation LANGUAGES CXX)

# Lock in C++17 and compiler warnings for every target in this folder
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -fsanitize=address -fno-omit-frame-pointer -g)
add_link_options(-fsanitize=address)

# Add an executable target for each data structure file
add_executable(binary_search_tree binary_search_tree.cpp)
add_executable(binary_heap binary_heap.cpp)
add_executable(two_three_tree two_three_tree.cpp)
add_executable(hash_table_sc hash_table_sc.cpp)
add_executable(hash_table_oa hash_table_oa.cpp)
add_executable(bloom_filter bloom_filter.cpp)


# Test files executables
add_executable(test_hash_table_oa tests/test_hash_table_oa.cpp)
add_executable(test_bloom_filter tests/test_bloom_filter.cpp)



add_executable(two_three_tree_printing two_three_tree_printing.cpp)
