#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "in_desk.h"
#include "root_pagept.h"

FILE* cre_fpage(const Page* p) {
    if (p == NULL) return NULL;
    char fn[128];
	if (p->pid == HEX_EMPTY) {
    	snprintf(fn, sizeof(fn), "Page_%s_%s.page", p->name, (char*)"NotPid(NotInAnyPile)");
	} else {
		snprintf(fn, sizeof(fn), "Page_%s_%u.page", p->name, p->pid);
	}
    return fopen(fn, "wb");
}

void page_save(const Page* p, FILE* fp, PageDiskHeader* Header) {
    if (page_check(p) != 0) return;
    if (fp == NULL || Header == NULL) return;

    memset(Header, 0, sizeof(*Header));
    memcpy(Header->magic, "PAGE", 4);
	Header->version = 1;
    Header->data_size = (uint32_t)p->size;
    Header->meta_len = (uint32_t)(strlen(p->Meta_data) + 1);
    Header->meta_cap = (uint32_t)p->meta_cap;
    Header->base_size = p->base_size;
    Header->nsize = p->nsize;
    Header->pid = p->pid;
    Header->flashpi = p->flashpi ? 1 : 0;
    memcpy(Header->ipile, p->ipile, sizeof(Header->ipile));
    memcpy(Header->name, p->name, sizeof(Header->name));

    fwrite(Header, sizeof(*Header), 1, fp);
    fwrite(p->Meta_data, 1, Header->meta_len, fp);
    fwrite(p->data, 1, Header->data_size, fp);
}

void read_fpage(Page* p, FILE* fp, PageDiskHeader* Header) {
    if (p == NULL || fp == NULL || Header == NULL) return;

    if (fread(Header, sizeof(*Header), 1, fp) != 1) {
        fprintf(stderr, "\033[1;31mThis File Format isn't Page format\n\033[0m");
        return;
    }
    if (memcmp(Header->magic, "PAGE", 4) != 0) {
        fprintf(stderr, "\033[1;31mThis file isn't Page file\n\033[0m");
        return;
    }
    if (Header->version != 1) {
        fprintf(stderr, "\033[1;31mUnknown Version\n\033[0m");
        return;
    }
    if (Header->meta_len > Header->meta_cap) {
        fprintf(stderr, "\033[1;31mBad meta length\n\033[0m");
        return;
    }

    p->size = Header->data_size;
    p->meta_cap = Header->meta_cap;
    p->base_size = Header->base_size;
    p->nsize = Header->nsize;
    p->pid = Header->pid;
    p->flashpi = Header->flashpi ? true : false;

    memcpy(p->ipile, Header->ipile, sizeof(p->ipile));
    memcpy(p->name, Header->name, sizeof(p->name));

    p->data = malloc(p->size);
    p->Meta_data = malloc(p->meta_cap);
    if (p->data == NULL || p->Meta_data == NULL) {
        free(p->data);
        free(p->Meta_data);
        p->data = NULL;
        p->Meta_data = NULL;
        return;
    }

    if (fread(p->Meta_data, 1, Header->meta_len, fp) != Header->meta_len) {
        free(p->data);
        free(p->Meta_data);
        p->data = NULL;
        p->Meta_data = NULL;
        return;
    }
    if (fread(p->data, 1, Header->data_size, fp) != Header->data_size) {
        free(p->data);
        free(p->Meta_data);
        p->data = NULL;
        p->Meta_data = NULL;
        return;
    }
}

FILE* cre_fpile(const Pile* pile) {
    if (pile == NULL) return NULL;
    char fn[64];
    snprintf(fn, sizeof(fn), "Pile_%s.pile", pile->name);
    printf("%s\n", fn);
    return fopen(fn, "wb");
}

void pile_save(const Pile* pile, FILE* fp, PileDiskHeader* Header) {
    if (pile == NULL || fp == NULL || Header == NULL) return;

    memset(Header, 0, sizeof(*Header));
    memcpy(Header->magic, "PILE", 4);
    Header->version = 1;
    Header->count = (uint32_t)pile->count;
    Header->next_pid = (uint32_t)pile->next_pid;
    strncpy(Header->name, pile->name, sizeof(Header->name) - 1);

    fwrite(Header, sizeof(*Header), 1, fp);
    if (pile->count > 0) {
        fwrite(pile->idx_id, sizeof(hex_t), pile->count, fp);
    }
}

void read_fpile(Pile* pile, FILE* fp, PileDiskHeader* Header) {
    if (pile == NULL || fp == NULL || Header == NULL) return;

    if (fread(Header, sizeof(*Header), 1, fp) != 1) {
        fprintf(stderr, "\033[1;31mErr: read Pile header failed\n\033[0m");
        return;
    }

    if (memcmp(Header->magic, "PILE", 4) != 0) {
        fprintf(stderr, "\033[1;31mThis file isn't Pile file\n\033[0m");
        return;
    }
    if (Header->version != 1) {
        fprintf(stderr, "\033[1;31mUnknown Version\n\033[0m");
        return;
    }

    pile->count = Header->count;
    pile->next_pid = Header->next_pid;
    strncpy(pile->name, Header->name, sizeof(pile->name) - 1);
    pile->name[sizeof(pile->name) - 1] = '\0';

    pile->capacity = Header->count > 0 ? Header->count : 1;
    pile->idx_id = malloc(pile->capacity * sizeof(hex_t));
    if (pile->idx_id == NULL) {
        pile->count = 0;
        pile->capacity = 0;
        return;
    }

    if (Header->count > 0 &&
        fread(pile->idx_id, sizeof(hex_t), Header->count, fp) != Header->count) {
        free(pile->idx_id);
        pile->idx_id = NULL;
        pile->count = 0;
        pile->capacity = 0;
        return;
    }
}