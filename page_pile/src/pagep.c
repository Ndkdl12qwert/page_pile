#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "pagep.h"

typedef struct {
    bool used;
    char name[48];
    Pile* pile;
} PileEntry;

static PileEntry g_pile_table[MAX_PILE_TABLE];

void Print_Exception(const Page* p) {
    fprintf(stderr, "\033[1;93m");
    fprintf(stderr, "Data: 0x%016" PRIxPTR "\n", (uintptr_t)p->data);
    fprintf(stderr, "Meta: 0x%016" PRIxPTR "\n", (uintptr_t)p->Meta_data);
    fprintf(stderr, "Name: %s\n", p->name);
    fprintf(stderr, "PID: %d\n", p->pid);
    fprintf(stderr, "InPile: %s\n", p->flashpi ? "TRUE" : "FALSE");
    fprintf(stderr, "Base: %d\n", p->base_size);
    fprintf(stderr, "Num: %d\n", p->nsize);
    fprintf(stderr, "\033[0m");

    fprintf(stderr, "\033[1;31mError: Page data corrupted (no '\\0' terminator)\n");
    fprintf(stderr, "See: page_pile/include/pagep.h (struct Page)\n");
    fprintf(stderr, "Page: %s\n\033[0m", p->name);
}
int page_check(const Page* p) {
	if (p == NULL || p->data == NULL) {
        fprintf(stderr, "\033[1;31mErr: Page or Data is NULL{Page-Object:[Exception->Error]}\n\033[0m");
		Print_Exception(p);
        return 1;
    }
	if (strnlen(p->data, p->size) == (size_t)p->size) {
        fprintf(stderr, "\033[1;31mErr: Page_DATA area broken (no '\\0' terminator found){Page-Object:[Exception->Error]}\n\033[0m");
		Print_Exception(p);
        return 1;
    }
	if (p->Meta_data[0] == '\0') {
		fprintf(stdout, 
			"\033[1;95mWarning: Page : '%s' have empty Meta_data{Page-Object:[Exception->Warning]}\n\033[0m",
			p->name
		);
	}
	return 0;
}

int page_init(Page* p, int bsize, int nsize, int id, const char* mda, const char* pame) {
	if (p == NULL) {
		fprintf(stderr, "\033[1;31mErr: illegal page pointer\n\033[0m");
		return 1;
	}
	if (bsize == 0 || nsize == 0) {
		fprintf(stderr, "\033[1;31mErr: base/number size illegal\n\033[0m");
		return 1;
	}

	p->base_size = bsize;
	p->nsize = nsize;
	size_t byte = (size_t)bsize * (size_t)nsize * (size_t)sizeof(char);
	p->size = byte;
	p->data = malloc(byte);
	p->pid = id;

	p->flashpi = false;
	strcpy(p->name, pame);
	
	if (p->data==NULL) {
		fprintf(stderr, "\033[1;31mErr: Allocation failed\n\033[0m");
		return 1;
	}

	memset(p->data, 0, byte);

	if (strlen(mda) >= sizeof(p->Meta_data)) {
    	fprintf(stderr, "\033[1;31mErr: Size overflow (please keep MetaData size under 512)\n\033[0m");
    	free(p->data);
		p->data = NULL;
    	return 1;
	}

	strcpy(p->Meta_data, mda); 
	if (page_check(p) != 0) return 1;
	return 0;
}

void page_write_data(Page* p, const char* wpd, const char* mode) {
	page_check(p);
	if (strlen(wpd) + 1 > p->size) {
		fprintf(stderr, "\033[1;31mErr: Size overflow (please keep Data size under %lld)\n\033[0m", p->size);
    	return;
	}

	if (strcmp(mode, "w_cov") == 0) {
		memset(p->data, 0, p->size);
		strcpy(p->data, wpd);
	} else if (strcmp(mode, "w_add") == 0) {
		if (p->data[0] == '\0') {
			fprintf(stderr, "Please use 'cov' model\n");
			return;
		}

		size_t cap = p->size;
		if (cap == 0) { perror("size"); return; };
		size_t len = strlen(p->data);

		if (len >= cap) {
 			p->data[cap - 1] = '\0';
    		len = cap - 1;
		}

		size_t need = strlen(wpd);

		if (need >= cap - len) {
    		fprintf(stdout,
        		"\033[1;95mWarning: char: '%s' size + Raw existing data > Max data Capacity, automatic Truncate\n\033[0m",
       			wpd
			);
    		size_t remain = cap - 1 - len;
    		size_t ncopy = need < remain ? need : remain;
    		memcpy(p->data + len, wpd, ncopy);
    		p->data[len + ncopy] = '\0';
		} else {
    		memcpy(p->data + len, wpd, need + 1);
		}
	} else if (strcmp(mode, "w_md") == 0) {
		if (strlen(wpd) >= sizeof(p->Meta_data)) {
    		fprintf(stderr, "\033[1;31mErr: Size OVERFLOW (please keep MetaData size under 512)\n\033[0m");
    		return;
		}

		strcpy(p->Meta_data, wpd);
	} else {
		fprintf(stderr, "\033[1;31mErr: Unknown Order: %s\n\033[0m", mode);
		return;
	}
}
void page_read_data(const Page* p, char outc[], size_t outsize, const char* mode) {
	page_check(p);
	if (strcmp(mode, "r_d") == 0) {
		if (strlen(p->data) + 1 > outsize) {
			fprintf(stderr, "\033[1;31mErr: The receiving array is too small: %lld\n\033[0m", outsize);
			return;
		}
		strcpy(outc, p->data);
	} else if (strcmp(mode, "r_md") == 0) {
		if (strlen(p->data) >= outsize) {
			fprintf(stderr, "\033[1;31mErr: The receiving array is too small: %lld\n\033[0m", outsize);
			return;
		}
		strcpy(outc, p->Meta_data);
	} else {
		fprintf(stderr, "\033[1;31mErr: Unknown Order: %s\n\033[0m", mode);
		return;
	}
}
void page_destroy(Page* p) {
	if (p == NULL) {
        return;
    }
    if (p->data == NULL) {
        return; 
    }

	free(p->data);
    p->data = NULL;
    p->size = 0;
    
    memset(p->Meta_data, 0, sizeof(p->Meta_data));
    p->flashpi = false;

    printf("\033[1;32mSuccess: Page '%s' (ID:%d) destroyed.\n\033[0m", p->name, p->pid);
}

Pile* find_pile_by_name(const char* name) {
    if (name == NULL) return NULL;
    for (size_t i = 0; i < MAX_PILE_TABLE; i++) {
        if (g_pile_table[i].used &&
            strcmp(g_pile_table[i].name, name) == 0) {
            return g_pile_table[i].pile;
        }
    }
    return NULL;
}
int check_pile_dd(const Pile* pile) {
    if (pile == NULL) {
        return 1; 
    }

    if (strcmp(pile->name, "Destroyed") == 0) {
        return 1;
    }

    return 0;
}
int pile_init(Pile* pile, const char* name) {
    if (pile == NULL || name == NULL) return 1;
    if (strlen(name) >= sizeof(pile->name)) {
        fprintf(stderr, "\033[1;31mErr: Pile name too long\n\033[0m");
        return 1;
    }

    for (size_t i = 0; i < MAX_PILE_TABLE; i++) {
        if (g_pile_table[i].used &&
            strcmp(g_pile_table[i].name, name) == 0) {
            fprintf(stderr, "\033[1;31mErr: Pile name '%s' already exists\n\033[0m", name);
            return 1;
        }
    }

    size_t slot = MAX_PILE_TABLE;
    for (size_t i = 0; i < MAX_PILE_TABLE; i++) {
        if (!g_pile_table[i].used) {
            slot = i;
            break;
        }
    }
    if (slot == MAX_PILE_TABLE) {
        fprintf(stderr, "\033[1;31mErr: Pile table full\n\033[0m");
        return 1;
    }

    pile->count = 0;
    memset(pile->idx_id, 0, sizeof(pile->idx_id));
    strncpy(pile->name, name, sizeof(pile->name) - 1);
    pile->name[sizeof(pile->name) - 1] = '\0';

    g_pile_table[slot].used = true;
    strncpy(g_pile_table[slot].name, name, sizeof(g_pile_table[slot].name) - 1);
    g_pile_table[slot].name[sizeof(g_pile_table[slot].name) - 1] = '\0';
    g_pile_table[slot].pile = pile;

    return 0;
}

void page_in_pile(Pile* pile, Page* p) {
    if (pile == NULL || p == NULL) return;
    if (page_check(p) != 0) return;

    if (pile->count >= MAX_PILE) {
        fprintf(stderr, "\033[1;31mErr: Pile is full\n\033[0m");
        return;
    }
    if (p->flashpi) {
        fprintf(stderr, "\033[1;31mErr: Page '%s' already in a pile\n\033[0m", p->name);
        return;
    }

    p->flashpi = true;
    pile->idx_id[pile->count++] = p->pid;

    strncpy(p->ipile, pile->name, sizeof(p->ipile) - 1);
    p->ipile[sizeof(p->ipile) - 1] = '\0';
}
void page_pop_pile_by_page(Page* p) {
    if (p == NULL || !p->flashpi) return;

    Pile* pile = find_pile_by_name(p->ipile);
    if (pile == NULL) {
        fprintf(stderr, "\033[1;31mErr: Pile '%s' not found\n\033[0m", p->ipile);
        return;
    }

    int del_pos = -1;
    for (size_t i = 0; i < pile->count; i++) {
        if (pile->idx_id[i] == p->pid) {
            del_pos = (int)i;
            break;
        }
    }
    if (del_pos == -1) {
        fprintf(stderr, "\033[1;31mErr: pid %d not found in pile '%s'\n\033[0m",
                p->pid, pile->name);
        return;
    }

    memmove(&pile->idx_id[del_pos],
            &pile->idx_id[del_pos + 1],
            (pile->count - del_pos - 1) * sizeof(int));

    pile->count--;
    pile->idx_id[pile->count] = 0;

    p->flashpi = false;
    p->ipile[0] = '\0';
}
void pile_destroy(Pile* pile) {
    if (pile == NULL) return;

    for (size_t i = 0; i < MAX_PILE_TABLE; i++) {
        if (g_pile_table[i].used && g_pile_table[i].pile == pile) {
            g_pile_table[i].used = false;
            g_pile_table[i].name[0] = '\0';
            g_pile_table[i].pile = NULL;
            break;
        }
    }

    pile->count = 0;
    memset(pile->idx_id, 0, sizeof(pile->idx_id));
    strncpy(pile->name, "Destroyed", sizeof(pile->name) - 1);
    pile->name[sizeof(pile->name) - 1] = '\0';
}