cmake_minimum_required(VERSION 3.15)
project(Page_Pile VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra)

add_library(Page_Pile SHARED page_pile/src/pagep.c)

target_include_directories(Page_Pile PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/page_pile/include
)

target_compile_definitions(Page_Pile PRIVATE PAGE_PILE_EXPORTS)