# PAGE_PILE

[English](README.md) | **简体中文**

一个用 C 语言手写的微型 Page/Pile 数据模型，灵感来源于桌上的纸堆。

## 核心概念

- **Page（纸）**：一张纸。包含元数据、名字、`pid`、状态，以及动态分配的正文区 `data`。
- **Pile（纸堆）**：一堆纸。只保存页 ID，支持入堆、出堆。
- **ipile + pid**：逻辑索引。`Page` 通过堆名 `ipile` 知道自己属于哪个堆，通过 `pid` 知道自己在堆内的编号。

## 特性

- 安全的写入模式：`w_cov` 覆盖、`w_add` 追加、`w_md` 写元数据
- 安全的读取模式：`r_d` 读正文、`r_md` 读元数据
- 容量检查，`w_add` 超长时自动截断并警告
- `page_check` 检测空指针、损坏的 data 区、缺失 `\0`
- 堆注册表：`g_pile_table` 维护「堆名 -> `Pile*`」映射
- `page_pop_pile_by_page(Page*)` 只靠 `Page` 的 `ipile` 和 `pid` 就能出堆
- 错误诊断输出包含指针地址、页面信息
- 在 `-Wall -Wextra -Werror` 下干净编译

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
```

## 构建

```bash
gcc --std=c23 -Wall -Wextra -Werror -I page_pile/include \
    t.c page_pile/src/pagep.c -o testr
./testr
```

## 示例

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

## 目录结构

```text
page_pile/
├── include/
│   └── pagep.h
├── src/
│   └── pagep.c
├── README.md
├── README-zh_CN.md
├── LICENSE
└── .gitignore
```

## 说明

- `g_pile_table` 是 `pagep.c` 内部私有实现，不暴露在头文件里。
- 堆名必须唯一。
- `ipile` 是逻辑名称，不是指针，因此以后可以原样写入 `.page` 文件。
- `pid` 是这张纸在所属堆内部的编号。
- 目前尚未实现 `.page` 落盘，计划后续加入。
```
