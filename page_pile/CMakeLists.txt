set(CMAKE_C_COMPILER "D:/msys64/ucrt64/bin/gcc.exe")
cmake_minimum_required(VERSION 3.15)
project(Page_Pile VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra)

add_library(Page_Pile SHARED
    src/root_pagept.c
    src/print_info.c
	src/op_bf.c
	src/op_recbf.c
)

include(GenerateExportHeader)
generate_export_header(Page_Pile BASE_NAME PP)

target_include_directories(Page_Pile PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}
)

target_compile_definitions(Page_Pile PRIVATE PAGE_PILE_EXPORTS)