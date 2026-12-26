#ifndef PAGEP_H
#define PAGEP_H

#include <stdlib.h>
#include <stdbool.h>
#include "pp_export.h"

#define DEFAULT_BASE 16
#define MAX_PILE 131072
#define MAX_PILE_TABLE 2048
#define PILE_INIT_CAP 1024
typedef struct {
	size_t size;
	size_t meta_cap;
	bool flashpi;
	char* data;
	char* Meta_data;
	char ipile[48];
	char name[48];
	int base_size;
	int nsize;
	int pid;
} Page;

typedef struct {
    char name[48];
    size_t count;
    size_t capacity;
    int next_pid;
    int* idx_id;
} Pile;

#ifdef __cplusplus
extern "C" {
#endif

PP_EXPORT int page_init(Page* p, int bsize, int nsize,
              const char* mda, const char* pame);
PP_EXPORT int page_check(const Page* p);
PP_EXPORT void page_write_data(Page* p, const char* wpd, const char* mode);
PP_EXPORT void page_read_data(const Page* p, char outc[], size_t outsize, const char* mode);
PP_EXPORT void page_destroy(Page* p);

PP_EXPORT int pile_init(Pile* pile, const char* name);
PP_EXPORT void page_in_pile(Pile* pile, Page* p);
PP_EXPORT void page_pop_pile(Pile* pile, Page* p);
PP_EXPORT void page_pop_pile_by_page(Page* p);
PP_EXPORT Pile* find_pile_by_name(const char* name);
PP_EXPORT void pile_destroy(Pile* pile);

#ifdef __cplusplus
}
#endif

#endif // PAGEP_H