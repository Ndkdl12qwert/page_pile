#ifndef IN_DISK_H
#define IN_DISK_H
#include <stdio.h>
#include <inttypes.h>
#include "root_pagept.h"
#include "pp_export.h"
#define PAGE_MAGIC "PAGE"

typedef struct {
    char     magic[4];
	uint32_t version;
    uint32_t data_size;
    uint32_t meta_len;
    uint32_t meta_cap;
    int32_t  base_size;
    int32_t  nsize;
    hex_t    pid;
    uint8_t  flashpi;
    uint8_t  reserved[3];
    char     ipile[48];
    char     name[48];
} PageDiskHeader;

typedef struct {
	char     name[48];
	char     magic[4];
	uint32_t version;
	uint32_t count;
	uint32_t next_pid;
	uint32_t reserved;
} PileDiskHeader;


#ifdef __cplusplus
extern "C" {
#endif

PP_EXPORT FILE* cre_fpage(const Page* p);
PP_EXPORT void page_save(const Page* p, FILE* fp, PageDiskHeader* Header);
PP_EXPORT void read_fpage(Page* p, FILE* fp, PageDiskHeader* Header);

PP_EXPORT FILE* cre_fpile(const Pile* p);
PP_EXPORT void pile_save(const Pile* pile, FILE* fp, PileDiskHeader* Header);
PP_EXPORT void read_fpile(Pile* pile, FILE* fp, PileDiskHeader* Header);\

PP_EXPORT int page_verify_in_dir(const char* dir, Pile* piles, size_t pile_count);
PP_EXPORT int pile_recover_dir(const char* dir, Pile* piles, size_t max_piles, size_t* out_pile_count);

#ifdef __cplusplus
}
#endif

#endif // IN_DISK_H