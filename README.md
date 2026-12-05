# PAGE_PILE 📄📚

> **A micro Page/Pile data model written in C, inspired by a stack of papers on a desk.**
> 一个用 C 语言手写的微型 Page/Pile 数据模型，灵感来源于桌上的纸堆。

## 💡 核心概念 (Concept)

*   **Page (纸)**：一张纸有纸头（元数据、名字、ID、状态）和正文区域（动态分配的 `data` 区）。
*   **Pile (纸堆)**：一堆纸，由一个只记录 `ID` 数组的轻量级结构管理。

## 🚀 特性 (Features)

*   **绝对安全的内存读写**：内置严格的容量检查，支持覆盖写 (`w_cov`) 和追加写 (`w_add`)。追加超长时自动执行**安全截断**并报警，绝不越界崩溃。
*   **极致的内存对齐**：`Page` 结构体经过精心重排，消除了内部 Padding，完美贴合 8 字节对齐。
*   **严密的防御机制**：`page_check` 充当全场安检员，杜绝野指针和断裂的内存访问。
*   **标准的库封装**：接口与实现分离（`.h` 和 `.c`），包含 Include Guards 和 C++ 兼容声明 (`extern "C"`)。

## 🛠️ 目前的 API

```c
// 初始化一张 Page（分配内存、设定 ID、容量、名字等）
int page_init(Page* p, int bsize, int nsize, int id, const char* mda, const char* pame);

// 万能读写（支持 w_cov 覆盖写，w_add 追加写，w_md 写元数据）
void page_write_data(Page* p, const char* wpd, const char* mode);
void page_read_data(const Page* p, char outc[], size_t outsize, const char* mode);

// 初始化一个 Pile 纸堆
int pile_init(Pile* pile, const char* name);

// 纸的入堆与出堆
void page_in_pile(Pile* pile, Page* p);
void page_pop_pile(Pile* pile, Page* p);
