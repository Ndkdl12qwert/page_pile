#include <dirent.h>
#include <sys/stat.h>
#include "root_pagept.h"
#include "in_desk.h"

static int has_suffix(const char* s, const char* suffix) {
    size_t n = strlen(s);
    size_t m = strlen(suffix);
    return n >= m && strcmp(s + n - m, suffix) == 0;
}

static Pile* find_pile_in_array(Pile* piles, size_t count, const char* name) {
    for (size_t i = 0; i < count; i++) {
        if (strcmp(piles[i].name, name) == 0) return &piles[i];
    }
    return NULL;
}

static bool pile_has_pid(const Pile* pile, hex_t pid) {
    for (size_t i = 0; i < pile->count; i++) {
        if (pile->idx_id[i] == pid) return true;
    }
    return false;
}

int page_verify_in_dir(const char* dir, Pile* piles, size_t pile_count) {
    if (dir == NULL || piles == NULL) return 1;

    DIR* d = opendir(dir);
    if (d == NULL) return 1;

    int ok = 0, bad = 0;
    struct dirent* ent;

    while ((ent = readdir(d)) != NULL) {
        if (!has_suffix(ent->d_name, ".page")) continue;

        char path[512];
        snprintf(path, sizeof(path), "%s/%s", dir, ent->d_name);

        FILE* fp = fopen(path, "rb");
        if (!fp) continue;

        PageDiskHeader h;
        if (fread(&h, sizeof(h), 1, fp) != 1) {
            fclose(fp);
            bad++;
            continue;
        }
        fclose(fp);

        if (memcmp(h.magic, "PAGE", 4) != 0) {
            bad++;
            continue;
        }

        Pile* owner = find_pile_in_array(piles, pile_count, h.ipile);
        if (owner == NULL) {
            printf("Page %s: pile '%s' not found\n", ent->d_name, h.ipile);
            bad++;
            continue;
        }
        if (!pile_has_pid(owner, h.pid)) {
            printf("Page %s: pid %u not in pile '%s'\n",
                   ent->d_name, (unsigned)h.pid, owner->name);
            bad++;
            continue;
        }
        ok++;
    }

    closedir(d);
    printf("page verify: %d ok, %d bad\n", ok, bad);
    return bad ? 1 : 0;
}

int pile_recover_dir(const char* dir, Pile* piles, size_t max_piles, size_t* out_pile_count) {
    if (dir == NULL || piles == NULL || out_pile_count == NULL) return 1;
    *out_pile_count = 0;

    DIR* d = opendir(dir);
    if (d == NULL) return 1;

    struct dirent* ent;
    while ((ent = readdir(d)) != NULL) {
        if (!has_suffix(ent->d_name, ".pile")) continue;
        if (*out_pile_count >= max_piles) break;

        char path[512];
        snprintf(path, sizeof(path), "%s/%s", dir, ent->d_name);

        FILE* fp = fopen(path, "rb");
        if (!fp) continue;

        PileDiskHeader h;
        Pile pile;
        memset(&pile, 0, sizeof(pile));
        read_fpile(&pile, fp, &h);
        fclose(fp);

        if (pile.count > 0 && pile.idx_id == NULL) continue;
        piles[*out_pile_count] = pile;
        (*out_pile_count)++;
    }

    closedir(d);
    return 0;
}