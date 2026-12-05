#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEFLUAT_BASE 16

typedef struct {
	int base_size;
	size_t size;
	int nsize;
	char* data;
	char Meta_data[512];
	bool falshst;
} Page;

int page_init(Page* p, int bsize, int nsize, char mda[]) {
	p->base_size = bsize;
	p->nsize = nsize;
	size_t byte = (size_t)bsize * (size_t)nsize * (size_t)sizeof(char);
	p->size = byte;
	p->data = malloc(byte);
	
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

void page_write_data(Page* p, char wpd[], char* mode) {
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

int main () {
	Page p3;
    page_init(&p3, DEFLUAT_BASE, 4, "t3");
	printf("%lld\n", p3.size);
	char fill[100];
	memset(fill, 'A', 63);
	fill[64] = '\0';
    page_write_data(&p3, fill, "w_cov");
    printf("Before overflow: len=%zu\n", strlen(p3.data));

    page_write_data(&p3, "BC", "w_add"); 
    
    printf("After overflow:  len=%zu\n", strlen(p3.data));
    printf("Data: [%s]\n", p3.data);

    free(p3.data);
    return 0;
}