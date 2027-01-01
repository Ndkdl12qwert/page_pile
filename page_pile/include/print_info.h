#ifndef PRINT_INFO_H
#define PRINT_INFO_H

#include "pp_export.h"
#include "root_pagept.h"

#ifdef __cplusplus
extern "C" {
#endif

PP_EXPORT void print_info_page(const Page* p);
PP_EXPORT void print_hex_address(const Page* p);

#ifdef __cplusplus
}
#endif

#endif // PRINT_INFO_H