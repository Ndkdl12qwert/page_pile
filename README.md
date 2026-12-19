# PAGE_PILE

A micro Page/Pile data model written in C, inspired by a stack of papers on a desk.

## Concept

- **Page**: one sheet. Has metadata, name, pid, state, and a dynamically allocated data area.
- **Pile**: a stack of papers. Stores page IDs and supports push/pop.
- **ipile + pid**: logical index. A Page knows which pile it belongs to by pile name, and its slot inside the pile by pid.

## Features

- Safe write modes: `w_cov` (overwrite), `w_add` (append), `w_md` (metadata)
- Safe read modes: `r_d` (data), `r_md` (metadata)
- Capacity checks and automatic truncation on `w_add`
- `page_check` detects null pointers, broken data, and missing `\0`
- Pile registry: `g_pile_table` maps pile name -> `Pile*`
- `page_pop_pile_by_page(Page*)` can pop a page using only its `ipile` and `pid`
- Diagnostic error output with pointer addresses and page info
- Compiles cleanly with `-Wall -Wextra -Werror`

## API

```c
int page_init(Page* p, int bsize, int nsize, int id, const char* mda, const char* pame);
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

## Build

```bash
gcc --std=c23 -Wall -Wextra -Werror -I page_pile/include \
    t.c page_pile/src/pagep.c -o testr
./testr
```

## Example

```c
Page p;
Pile pile;

page_init(&p, 16, 4, 7, "MetaOK", "Page-OK");
pile_init(&pile, "PileOK");

page_in_pile(&pile, &p);
printf("ipile=%s pid=%d count=%zu\n", p.ipile, p.pid, pile.count);

page_pop_pile_by_page(&p);
printf("after pop: ipile='%s' flashpi=%d count=%zu\n",
       p.ipile, p.flashpi, pile.count);

pile_destroy(&pile);
page_destroy(&p);
```

## Layout

```text
page_pile/
├── include/
│   └── pagep.h
├── src/
│   └── pagep.c
├── README.md
├── LICENSE
└── .gitignore
```

## Notes

- `g_pile_table` is internal to `pagep.c`, not exposed in the header.
- Pile names must be unique.
- `ipile` is a logical name, not a pointer, so it can be persisted to `.page` files later.
- `pid` is the page ID inside its pile.
```

你可以把之前的**手绘结构图**和 **benchmark 数据**放进 README 的 `Design` / `Benchmark` 小节。提交前确认 `.gitignore` 已经挡掉 `testr.exe`、`error_test`、`build/`。
