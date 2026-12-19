#ifndef PAGEP_H
#define PAGEP_H

#include <stdlib.h>
#include <stdbool.h>

#define DEFAULT_BASE 16
#define MAX_PILE 131072
#define MAX_PILE_TABLE 2048

typedef struct {
	size_t size;
	bool flashpi;
	char* data;
	char Meta_data[512];
	char ipile[48];
	char name[48];
	int base_size;
	int nsize;
	int pid;
} Page;

typedef struct {
	char name[48];
	size_t count;
	int idx_id[MAX_PILE];
} Pile;

#ifdef __cplusplus
extern "C" {
#endif

int page_init(Page* p, int bsize, int nsize, int id,
              const char* mda, const char* pame);
int page_check(const Page* p);
void page_write_data(Page* p, const char* wpd, const char* mode);
void page_read_data(const Page* p, char outc[], size_t outsize, const char* mode);
void page_destroy(Page* p);

int pile_init(Pile* pile, const char* name);
void page_in_pile(Pile* pile, Page* p);
void page_pop_pile(Pile* pile, Page* p);
void page_pop_pile_by_page(Page* p);
Pile* find_pile_by_name(const char* name);
void pile_destroy(Pile* pile);

#ifdef __cplusplus
}
#endif

#endif // PAGEP_H