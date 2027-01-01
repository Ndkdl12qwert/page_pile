#include "root_pagept.h"
#include "print_info.h"
#include <stdio.h>
#include <inttypes.h>

void print_info_page(const Page* p) {
	if (page_check(p) != 0) {
		fprintf(stderr, "\033[1;31mDo not print bad page information\n\033[0m");
		return;
	}
	printf("== Page_name= %s ==\n", p->name);
	printf("Data        : %s\n", p->data);
	printf("Meta_Data   : %s\n", p->Meta_data);
	printf("Size        : %zu\n", p->size);
	printf("MetaD_CAP   : %zu\n", p->meta_cap);
	printf("FlashPile   : %s\n", bool_str(p->flashpi));
	if ((hex_t)p->pid != HEX_EMPTY) printf("PagePid     : %d\n", p->pid);
	printf("InWherePile?: %s\n", p->ipile);
	return;
}

void print_hex_address(const Page* p) {
	if (page_check(p) != 0) {
		fprintf(stderr, "\033[1;31mDo not print bad page information\n\033[0m");
		return;
	}
	fprintf(stderr, "Data: 0x%016" PRIxPTR "\n", (uintptr_t)p->data);
    fprintf(stderr, "Meta: 0x%016" PRIxPTR "\n", (uintptr_t)p->Meta_data);
	return;
}