#ifndef PAGEP_H
#define PAGEP_H

#include <stdlib.h>
#include <stdbool.h>

#define DEFAULT_BASE 16
#define MAX_PILE 256

typedef struct {
	size_t size;
	char* data;
	bool flashpi;
	char ipile;
	char Meta_data[512];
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

int page_init(Page* p, int bsize, int nsize, int id, const char* mda, const char* pame);
int page_check(const Page* p);
int check_pile_dd(const Pile* pile);
void page_write_data(Page* p, const char* wpd, const char* mode);
void page_read_data(const Page* p, char outc[], size_t outsize, const char* mode);
int pile_init(Pile* pile, const char* name);
void page_in_pile(Pile* pile, Page* p);
void page_pop_pile(Pile* pile, Page* p);
void page_destroy(Page* p);
void pile_destroy(Pile* pile);
#ifdef __cplusplus
}
#endif

#endif // PAGEP_H