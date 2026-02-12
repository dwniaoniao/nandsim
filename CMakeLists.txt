cmake_minimum_required(VERSION 3.16)
project(nandsim)

set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_C_FLAGS_DEBUG "-g -O0")

add_executable(nandsim nandsim.c common.c)
add_executable(nand_read nand_read.c common.c)
add_executable(nand_write nand_write.c common.c)
add_executable(nand_erase nand_erase.c common.c)
add_executable(nbd_server nbd_server.c ftl.c common.c)

