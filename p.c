#include <stdio.h>
#include <stdlib.h>
#include "pagep.h"

int main () {
    Page p3, p4;
    Pile i3;
    
    page_init(&p3, DEFAULT_BASE, 4, 3, "TestPage:t3", "p3");
    page_init(&p4, DEFAULT_BASE, 4, 4, "TestPage:t4", "p4");
    
    pile_init(&i3, "testpile");

    printf("--- 初始状态 ---\n");
    printf("Pile count: %zu, idx: [ ", i3.count);
    for (size_t i = 0; i < i3.count; i++) printf("%d ", i3.idx_id[i]);
    printf("]\n\n");

    page_in_pile(&i3, &p3);
    page_in_pile(&i3, &p4);

    printf("--- 入堆后 ---\n");
    printf("Pile count: %zu, idx: [ ", i3.count);
    for (size_t i = 0; i < i3.count; i++) printf("%d ", i3.idx_id[i]);
    printf("]\n\n");

    page_pop_pile(&i3, &p3);

    printf("--- p3 出堆后 ---\n");
    printf("Pile count: %zu, idx: [ ", i3.count);
    for (size_t i = 0; i < i3.count; i++) printf("%d ", i3.idx_id[i]);
    printf("]\n");

    free(p3.data);
    free(p4.data);
    
    return 0;
}