#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "root_pagept.h"

typedef struct {
    bool used;
    char name[48];
    Pile* pile;
} PileEntry;

static PileEntry g_pile_table[MAX_PILE_TABLE];

void Print_Exception(const Page* p) {
    fprintf(stderr, "\033[1;93m");
    fprintf(stderr, "Data  : 0x%016" PRIxPTR "\n", (uintptr_t)p->data);
    fprintf(stderr, "Meta  : 0x%016" PRIxPTR "\n", (uintptr_t)p->Meta_data);
    fprintf(stderr, "Name  : %s\n", p->name);
    fprintf(stderr, "PID   : %d\n", p->pid);
    fprintf(stderr, "InPile: %s\n", p->flashpi ? "TRUE" : "FALSE");
    fprintf(stderr, "Base  : %d\n", p->base_size);
    fprintf(stderr, "Num   : %d\n", p->nsize);
    fprintf(stderr, "\033[0m");

    fprintf(stderr, "\033[1;31mError: Page data corrupted (no '\\0' terminator)\n");
    fprintf(stderr, "See: page_pile/include/pagep.h (struct Page)\n");
    fprintf(stderr, "Page: %s\n\033[0m", p->name);
}

const char* bool_str(bool b) {
    return b ? "true" : "false";
}

int page_check(const Page* p) {
	if (p == NULL || p->data == NULL || p->Meta_data == NULL) {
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

int page_init(Page* p, int bsize, int nsize, const char* mda, const char* pame) {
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
	size_t need = strlen(mda) + 1;
	p->meta_cap = need < 64 ? 64 : need;
	p->Meta_data = malloc(p->meta_cap);
	const char* empty_str = "Not in any pile";
	strcpy(p->ipile, empty_str);
	if (p->Meta_data == NULL) {
    	free(p->data);
    	p->data = NULL;
    	return 1;
	}
	memcpy(p->Meta_data, mda, need);
	p->pid = HEX_EMPTY;

	p->flashpi = false;
	strcpy(p->name, pame);
	
	if (p->data==NULL || p->Meta_data==NULL) {
		fprintf(stderr, "\033[1;31mErr: Allocation failed(Data or MetaData)\n\033[0m");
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

void page_destroy(Page* p) {
    if (p == NULL) return;

    if (p->data != NULL) {
        free(p->data);
        p->data = NULL;
    }

    if (p->Meta_data != NULL) {
        memset(p->Meta_data, 0, p->meta_cap);
        free(p->Meta_data);
        p->Meta_data = NULL;
    }

    p->size = 0;
    p->meta_cap = 0;
    p->flashpi = false;
    p->ipile[0] = '\0';
    p->name[0] = '\0';
    p->base_size = 0;
    p->nsize = 0;
    p->pid = 0;
}

// extra↓
void page_write_data(Page* p, const char* wpd, const char* mode) {
	page_check(p);
	if (strlen(wpd) + 1 > p->size) {
		fprintf(stderr, "\033[1;31mErr: Size overflow (please keep Data size under %zu)\n\033[0m", p->size);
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
		size_t need = strlen(wpd) + 1;
		if (need > p->meta_cap) {
 			size_t new_cap = p->meta_cap ? p->meta_cap : 64;
    		while (new_cap < need) new_cap *= 2;

    		char* tmp = realloc(p->Meta_data, new_cap);
    		if (tmp == NULL) {
        		fprintf(stderr, "\033[1;31mErr: Meta_data realloc failed\n\033[0m");
        		return;
    		}
    		p->Meta_data = tmp;
    		p->meta_cap = new_cap;
		}
		memcpy(p->Meta_data, wpd, need);
	} else {
		fprintf(stderr, "\033[1;31mErr: Unknown Order: %s\n\033[0m", mode);
		return;
	}
}
void page_read_data(const Page* p, char outc[], size_t outsize, const char* mode) {
	page_check(p);
	if (strcmp(mode, "r_d") == 0) {
		if (strlen(p->data) + 1 > outsize) {
			fprintf(stderr, "\033[1;31mErr: The receiving array is too small: %zu\n\033[0m", outsize);
			return;
		}
		strcpy(outc, p->data);
	} else if (strcmp(mode, "r_md") == 0) {
    	size_t need = strlen(p->Meta_data) + 1;
    	if (need > outsize) {
        	fprintf(stderr,
            	"\033[1;31mErr: The receiving array is too small: %zu\n\033[0m",
            	outsize);
        	return;
    	}
    	memcpy(outc, p->Meta_data, need);
	} else {
		fprintf(stderr, "\033[1;31mErr: Unknown Order: %s\n\033[0m", mode);
		return;
	}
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
    pile->capacity = PILE_INIT_CAP;
    pile->next_pid = 1;
    pile->idx_id = malloc(pile->capacity * sizeof(int));
    if (!pile->idx_id) return 1;
    memset(pile->idx_id, 0, pile->capacity * sizeof(int));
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

    if (p->flashpi) {
        fprintf(stderr, "\033[1;31mErr: Page '%s' already in a pile\n\033[0m", p->name);
        return;
    }

    if (pile->count >= MAX_PILE) {
        fprintf(stderr,
            "\033[1;31mErr: Pile is full. Increase 'MAX_PILE' to add more pages.\n\033[0m");
        return;
    }

	if (pile->count >= pile->capacity) {
    	size_t new_cap = pile->capacity * 2;
    	hex_t* tmp = realloc(pile->idx_id, new_cap * sizeof(int));
    	if (!tmp) {
        	fprintf(stderr, "Err: realloc failed\n");
        	return;
    	}
    	pile->idx_id = tmp;
    	pile->capacity = new_cap;
	}

    p->pid = pile->next_pid++;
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
void page_pop_pile(Pile* pile, Page* p) {
    if (pile == NULL || p == NULL) return;
    if (page_check(p) != 0) return;

    if (!p->flashpi) {
        fprintf(stderr, "\033[1;31mErr: Page '%s' is not in any pile\n\033[0m", p->name);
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
	p->pid = HEX_EMPTY;
	p->ipile[0] = '\0';
}
int pile_register(Pile* pile) {
    if (pile == NULL || pile->name[0] == '\0') return 1;

    for (size_t i = 0; i < MAX_PILE_TABLE; i++) {
        if (g_pile_table[i].used &&
            strcmp(g_pile_table[i].name, pile->name) == 0) {
            g_pile_table[i].pile = pile;
            return 0;
        }
    }

    for (size_t i = 0; i < MAX_PILE_TABLE; i++) {
        if (!g_pile_table[i].used) {
            g_pile_table[i].used = true;
            strncpy(g_pile_table[i].name, pile->name,
                    sizeof(g_pile_table[i].name) - 1);
            g_pile_table[i].name[sizeof(g_pile_table[i].name) - 1] = '\0';
            g_pile_table[i].pile = pile;
            return 0;
        }
    }
    return 1;
}
void pile_destroy(Pile* pile) {
    if (pile == NULL) return;

    if (pile->idx_id != NULL) {
        memset(pile->idx_id, 0, pile->capacity * sizeof(int));
        free(pile->idx_id);
        pile->idx_id = NULL;
    }

    pile->count = 0;
    pile->capacity = 0;
    pile->next_pid = 1;

    for (size_t i = 0; i < MAX_PILE_TABLE; i++) {
        if (g_pile_table[i].used && g_pile_table[i].pile == pile) {
            g_pile_table[i].used = false;
            g_pile_table[i].name[0] = '\0';
            g_pile_table[i].pile = NULL;
            break;
        }
    }

    free(pile->idx_id);
    strncpy(pile->name, "Destroyed", sizeof(pile->name) - 1);
    pile->name[sizeof(pile->name) - 1] = '\0';
}