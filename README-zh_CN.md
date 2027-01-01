# PAGE_PILE

> 一个从“桌上的纸堆”抽象出来的微型 C 语言 Page/Pile 数据模型。

**English** | [简体中文](README-zh_CN.md)

## 这是什么

PAGE_PILE 是一个小型的 C 语言数据模型：

- **Page（纸）**：一张纸，包含纸头（元数据、名字、pid、归属堆名）、状态、正文区。
- **Pile（纸堆）**：一堆纸，只保存页的 pid 索引，支持入堆、出堆、堆内自动编号。
- **入盘 / 出盘**：Page 可保存为 `.page` 二进制文件，Pile 可保存为 `.pile` 索引文件；支持按目录恢复。

它不是数据库，也不是高性能存储引擎。目标是把“纸、纸堆、入堆、出堆、入盘”这套直觉模型，用 C 语言落地成一套**边界清楚、能读写、能落盘、能恢复**的微型组件。

## 核心概念

- `Page`：一张纸。正文区 `data`、元数据 `Meta_data`、名字 `name`、所在堆名 `ipile`、堆内编号 `pid`。
- `Pile`：一堆纸。保存 `idx_id` 数组、`count`、`next_pid`，入堆时自动分配 `pid`。
- `ipile + pid`：逻辑索引。`ipile` 是堆名，`pid` 是堆内编号；跨堆定位靠这两个字段，不靠内存指针。
- `HEX_EMPTY`：未入堆哨兵值，表示这张纸当前没有有效 pid。

## 当前能力

- Page 初始化、销毁、状态检查
- 正文读写：`w_cov` 覆盖、`w_add` 追加、`r_d` 读取
- 元数据读写：`w_md`、`r_md`，支持动态扩容
- Pile 初始化、销毁、注册表
- 入堆 / 出堆，堆内 `pid` 自动分配
- 根据 `Page` 的 `ipile + pid` 自动反查所在堆并出堆
- Page / Pile 二进制入盘、读回
- 目录级恢复：扫描 `.pile` / `.page`，按 `ipile + pid` 对齐
- 诊断输出：地址、页信息、异常现场
- 支持编译为 `.dll` / `.so`
- `-Wall -Wextra` 无警告

## 目录结构

```text
page_pile/
├── include/
│   ├── root_pagept.h
│   ├── in_desk.h
│   ├── print_info.h
│   └── pp_export.h        # CMake 生成
├── src/
│   ├── root_pagept.c
│   ├── op_bf.c
│   └── print_info.c
├── build/
└── CMakeLists.txt
```

## 构建

### CMake（推荐）

```bash
cmake -B build
cmake --build build
```

Windows 生成：

```text
build/Page_Pile.dll
```

Linux / Termux 生成：

```text
build/libPage_Pile.so
```

### 手动编译 DLL（Windows）

```powershell
gcc --std=c23 -Wall -Wextra -I page_pile/include -shared -DPAGE_PILE_EXPORTS page_pile/src/root_pagept.c page_pile/src/op_bf.c page_pile/src/print_info.c -o Page_Pile.dll "-Wl,--out-implib,libPage_Pile.a"
```

### 链接测试程序

```powershell
gcc --std=c23 -Wall -Wextra -Werror -I page_pile/include -I page_pile/build t.c -L page_pile/build -lPage_Pile -o testr.exe
copy page_pile\build\Page_Pile.dll .
.\testr.exe
```

## 快速使用

### 1. 初始化一张纸

```c
#include "root_pagept.h"
#include "in_desk.h"
#include "print_info.h"

Page p;
page_init(&p, 16, 4, "MetaOK", "Page-OK");
page_write_data(&p, "HelloDisk", "w_cov");
```

### 2. 建堆并入堆

```c
Pile pile;
pile_init(&pile, "PileOK");
page_in_pile(&pile, &p);
```

入堆后：

- `p.pid` 由 `pile->next_pid++` 自动分配；
- `p.ipile` 写成 `"PileOK"`；
- `p.flashpi = true`。

### 3. 只传 Page 出堆

```c
page_pop_pile_by_page(&p);
```

内部通过 `p.ipile + p.pid` 找到所在堆，再删除索引。

### 4. 写入磁盘

```c
FILE* fp = cre_fpage(&p);
PageDiskHeader h;
page_save(&p, fp, &h);
fclose(fp);

FILE* pp = fopen("Pile_PileOK.pile", "wb");
PileDiskHeader ph;
pile_save(&pile, pp, &ph);
fclose(pp);
```

### 5. 读回

```c
Page p2;
memset(&p2, 0, sizeof(p2));

FILE* fp2 = fopen("Page_Page-OK_1.page", "rb");
PageDiskHeader h2;
read_fpage(&p2, fp2, &h2);
fclose(fp2);

print_info_page(&p2);
```

### 6. 目录级恢复

```c
Pile piles[8];
size_t count = 0;

pile_recover_dir(".", piles, 8, &count);
page_verify_in_dir(".", piles, count);
```

恢复逻辑：

- 读 `.pile` 恢复 `Pile` 索引；
- 读 `.page` 拿 `ipile + pid`；
- 用 `ipile` 找堆，用 `pid` 对 `idx_id`。

## 文件格式

### `.page`

```text
[PageDiskHeader]
[Meta_data bytes]
[data bytes]
```

Header 包含：`magic("PAGE")`、`version`、`data_size`、`meta_len`、`meta_cap`、`base_size`、`nsize`、`pid`、`flashpi`、`ipile`、`name`。

### `.pile`

```text
[PileDiskHeader]
[idx_id[count] 个 hex_t]
```

Header 包含：`magic("PILE")`、`version`、`count`、`next_pid`、`name`。

## 错误处理

- `page_check`：检查空指针、`data` 区、`Meta_data` 终止符。
- 容量不足、模式未知、超长、读缓冲太小：打印错误并返回，不越界。
- 入盘读取校验 `magic`、`version`、长度。
- `Print_Exception` / `print_hex_address` / `print_info_page`：诊断现场。

## 已知边界

- `Pile` 是内存运行时结构，`.pile` 只是索引快照。
- `.page` / `.pile` 目前是本机字节序、结构体直接写，不保证跨平台。
- 指针不落盘；磁盘只存逻辑字段。
- 目录恢复当前只处理单层目录。

## 许可

MIT License
