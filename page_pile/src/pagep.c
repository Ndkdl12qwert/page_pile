#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pagep.h"

int page_init(Page* p, int bsize, int nsize, int id, const char* mda, const char* pame) {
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
	return 0;
}

int page_check(const Page* p) {
	if (p == NULL || p->data == NULL) {
        fprintf(stderr, "\033[1;31mErr: Page or Data is NULL\n\033[0m");
        return 1;
    }
	if (strnlen(p->data, p->size) == (size_t)p->size) {
        fprintf(stderr, "\033[1;31mErr: Page_DATA area broken (no '\\0' terminator found)\n\033[0m");
        return 1;
    }
	if (p->Meta_data[0] == '\0') {
		fprintf(stdout, 
			"\033[1;95mWarning: Page : '%s' have empty Meta_data\n\033[0m",
			p->name
		);
	}
	return 0;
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

int pile_init(Pile* pile, const char* name) {
    if (pile == NULL || name == NULL) return 1;

    pile->count = 0;
    memset(pile->idx_id, 0, sizeof(pile->idx_id));
	if (strlen(name) >= sizeof(pile->name)) {
		fprintf(stderr, "\033[1;31mErr: Name so long: %s\n\033[0m", name);
		return 1;
	}
    strncpy(pile->name, name, sizeof(pile->name) - 1);
	pile->name[sizeof(pile->name) - 1] = '\0';

    return 0;
}

void page_in_pile(Pile* pile, Page* p) {
    page_check(p);
	check_pile_dd(pile);
    
    if (pile == NULL || pile->count >= MAX_PILE) {
        fprintf(stderr, "\033[1;31mErr: Pile is full!\n\033[0m");
        return;
    }

    if (p->flashpi == true) {
        fprintf(stderr, "\033[1;31mErr: Page: '%s' Already in the pile\n\033[0m", p->name);
        return;
    }
    
    p->flashpi = true;
    pile->idx_id[pile->count] = p->pid;
    pile->count++;
}

void page_pop_pile(Pile* pile, Page* p) {
    if (pile == NULL || p == NULL) return;
    page_check(p);
	check_pile_dd(pile);

    if (pile->count == 0) {
        fprintf(stderr, "\033[1;31mErr: Pile is empty!\n\033[0m");
        return;
    }

    if (p->flashpi == false) {
        fprintf(stderr, "\033[1;31mErr: Page '%s' is not in any pile\n\033[0m", p->name);
        return;
    }

    int del_pos = -1;
    for (size_t i = 0; i < pile->count; i++) {
        if (pile->idx_id[i] == p->pid) {
            del_pos = i;
            break;
        }
    }

    if (del_pos == -1) {
        fprintf(stderr, "\033[1;31mErr: Page ID %d not found in pile '%s'\n\033[0m", p->pid, pile->name);
        return;
    }

    memmove(&pile->idx_id[del_pos], 
            &pile->idx_id[del_pos + 1], 
            (pile->count - del_pos - 1) * sizeof(int));

    pile->count--;
    pile->idx_id[pile->count] = 0; 
    p->flashpi = false;

    printf("\033[1;32mSuccess: Page '%s' (ID:%d) popped from Pile '%s'\n\033[0m", 
           p->name, p->pid, pile->name);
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

void pile_destroy(Pile* pile) {
    if (pile == NULL) return;

    pile->count = 0;

    memset(pile->idx_id, 0, sizeof(pile->idx_id));

    strncpy(pile->name, "Destroyed", sizeof(pile->name) - 1);
    pile->name[sizeof(pile->name) - 1] = '\0';
    
    printf("\033[1;32mSuccess: Pile destroyed.\n\033[0m");
}