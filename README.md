# contacts-cli · 命令行通讯录

C 语言写的命令行通讯录。这是「阶段 0：C 语言 + Linux 工具」的验收项目，
目的是把这一阶段学过的东西串成一个能跑的程序。

> **状态：进行中。** 目前只有 `contact_add` 可用，其余功能在开发中。

---

## 这个项目在练什么

| 要练的 | 落在哪 |
|---|---|
| 多文件编译 | `main.c` / `contact.c` / `contact.h` / `storage.c` |
| Makefile | 自己的 `Makefile`（`make` / `make clean`） |
| 结构体 / 枚举 / 位操作 | `contact_t` / `enum sex` / `enum relation` / `tags` |
| 函数指针 | `qsort` + 自己写的 comparator |
| 动态内存管理 | `malloc` / `realloc` / `free`，退出时全部释放 |
| 宏与预处理器 | `#ifdef DEBUG` 切换调试版 |
| gdb | 故意造一个段错误，自己找出来 |
| git | 每一步一次有意义的提交 |

---

## 环境

- Ubuntu 26.04（虚拟机）
- gcc 15.2 / make 4.4 / gdb 17.1 / valgrind 3.26.0

---

## 目录

```
.
├── contact.h     数据结构与函数声明（唯一的"公共契约"）
├── contact.c     对内存中通讯录的所有操作
├── storage.c     读写文件（未开始）
├── main.c        菜单循环（未开始）
├── Makefile      未开始
└── README.md
```

---

## 编译与运行

当前阶段只有 `contact.c`，只能单独编译检查：

```bash
gcc -I. -Wall -Wextra -pedantic -c contact.c -o contact.o
```

完整程序需要 `Makefile` 就位后才能 `make`（未开始）。

---

## 当前进度

- [x] `contact.h`：宏、枚举、`contact_t`、`contact_list_t`、函数声明
- [x] `contact_add`：动态数组 + 满则翻倍扩容
- [ ] `contact_find`：按名字查找
- [ ] 增删改的其余部分
- [ ] 置顶 + 多级排序（`qsort`）
- [ ] `storage.c`：保存 / 加载
- [ ] `main.c`：菜单
- [ ] `Makefile`
- [ ] `#ifdef DEBUG`
- [ ] 用 gdb 定位一个故意造出来的段错误

---

## 设计说明

### 为什么用动态数组，不用固定长度数组

通讯录的人数事先不知道。固定 `contact_t items[100]` 要么浪费
（只存 3 个人也占 100 个人的内存），要么不够用（第 101 个人就装不下了）。

动态数组用 `realloc` 按需增长：

```
count    现在装了几个
capacity 最多能装几个
count == capacity → 扩容（容量翻倍）
```

**容量翻倍而不是每次加 1**：加 1 的话几乎每次添加都要 `realloc`
（= 申请新地 + 复制全部数据 + 释放旧地），而翻倍只需要在
1、2、4、8、16… 这些点上各做一次。

### 为什么把三个字段包成 `contact_list_t`

```c
/* 方案 A：三个参数到处传 */
int contact_add(contact_t *items, int *count, int *capacity, const contact_t *c);

/* 方案 B：包成一个结构体 */
int contact_add(contact_list_t *list, const contact_t *c);
```

选 B。以后要加「总人数上限」「是否有未保存的修改」这类新字段，
B 只改结构体定义一处，所有函数签名都不用动；A 要把每一个函数的参数列表都改一遍。

### 为什么性别用 `enum`，而"关系"用"粗分类 + 自由文本"

`enum` 适合**有限、固定、有名字**的选项。性别就是这种：

```c
enum sex { SEX_MALE, SEX_FEMALE };
```

它存的不是「男」这个字，是 `0` 或 `1`；显示的时候查表翻译成中文。
好处是编译器能拦住「往 `enum sex` 里塞字符串」这种错。

「关系」不行——弟弟、舅舅、姑妈、表哥……列举不完。所以拆成两层：

```c
enum relation relation;          /* 粗分类：家人 / 朋友 / 同学 / 同事 / 其他 */
char relation_note[REL_NOTE_LEN];/* 自由文本："舅舅"、"表哥" */
```

粗分类用来筛选和排序，自由文本用来记录细节。

### 位操作用在哪

`tags` 是 `unsigned`，每一位代表一个标签：

```c
c.tags |=  TAG_VIP;        /* 打上 VIP */
c.tags &= ~TAG_FAMILY;     /* 取消家人 */
if (c.tags & TAG_VIP) ...  /* 是不是 VIP */
```

一个 `unsigned` 装 32 个开关，不用 32 个 `int`。

---

## 遇到的问题及解决

### 1. `contact.h` 里 `#ifndef` 没写宏名

```c
#ifndef              /* ← 少了 CONTACT_H */
```

一个错带出三个错：

```
error: no macro name given in '#ifndef' directive
error: unknown type name 'contact_t'
error: request for member 'age' in something not a structure or union
```

原因：`#ifndef` 写坏了，预处理器认为条件不成立，从 `#ifndef` 到 `#endif`
之间的**全部内容被跳过**，`typedef struct {...} contact_t;` 根本没执行过。

**教训：修错永远从第一条开始改，改完重新编译再看。**

### 2. `realloc` 的对象搞错了

第一版写的是：

```c
realloc(list, capacity + 1);      /* 把整个"柜子"重新分配了 */
```

`list` 指向 `contact_list_t`（16 字节），`list->items` 才是指向那摞
`contact_t` 的指针。**扩容要换的是卡片，不是柜子。**

### 3. 漏了 `list->capacity = new_cap;`

`new_cap` 算出来、拿去 `realloc` 了，但没存回结构体。结果 `capacity`
永远是 0，程序"正常"跑过 4 个人，第 5 个人开始越界写。

```
第 4 次: 返回=0  count=5  capacity=0
```

**valgrind 当场抓到：**

```
Invalid write of size 8
   at contact_add (contact.c:16)
 Address 0x4aa03e0 is 0 bytes after a block of size 928 alloc'd
   by contact_add (contact.c:9)
```

928 字节 = 4 个格子 × 232 字节，`items[4]` 正好贴在这块地的屁股后面。

**教训：编译零警告 ≠ 写对了。动态数组要把 `count` 和 `capacity`
两个数都更新，少一个都是藏着不炸的 bug。**

### 4. 变量作用域

```c
if (list->count == list->capacity) {
    contact_t *q = realloc(...);
}                          /* q 在这里死亡 */
list->items = q;           /* error: 'q' undeclared */
```

**在 `{ }` 里声明的变量，出了这对方括号就不存在。**

而且 `list->items = q;` 本来就该在 `if` 里面——没扩容的时候，
`items` 一动都不该动。

---

## 参考

- 学习笔记：`notes/18-内存管理.md` 第四、十一节
