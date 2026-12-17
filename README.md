# contacts-cli · 命令行通讯录（2026.12.11-2026.12.17）

C 语言写的命令行通讯录。这是「阶段 0：C 语言 + Linux 工具」的验收项目，
目的是把这一阶段学过的东西串成一个能跑的程序。

> **状态：功能完成，待阶段 0 收尾。** 增删改查 + 置顶 + 普通区排序已可用，界面已拆到 `menu.c`，
> `Makefile` 多文件编译可用，**保存到文件 + 启动时从文件加载已可用**，
> **自定义标签已可在修改菜单里改**（回车不改），
> **`make DEBUG=1` 可编调试版**，
> **gdb 定位故意段错误已练完**（`make DEBUG_GDB=2` 可重现）。

---

## 这个项目在练什么

| 要练的 | 落在哪 |
|---|---|
| 多文件编译 | `main.c` / `contact.c` / `menu.c` |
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
├── contact.h     数据结构 + 数据层函数声明（公共契约）
├── contact.c     对内存中通讯录的所有操作 + 保存/加载文件
├── menu.h        界面层函数声明
├── menu.c        菜单、输入、打印
├── main.c        只剩 main()：菜单循环 + 分发
├── Makefile      多文件编译
└── README.md
```

---

## 编译与运行

```bash
make                # 发布版：编译出 ./contact（无调试输出）
make DEBUG=1        # 调试版：编译时带 -DDEBUG，多打调试输出
make DEBUG_GDB=2    # 打开故意埋的段错误（list.items=NULL），用来复习 gdb
make clean          # 删掉全部 .o 和可执行文件
```

`DEBUG_GDB` 是单独于 `DEBUG` 的调试开关：练 gdb 时只复现段错误，
不想把 `DEBUG` 的扩容地址、置顶人数那些打印一起带出来。
平时 `make` / `make DEBUG=1` 都不会把那段代码编进去。

`-g` 一直带着，给 gdb 生成调试信息。

⚠️ **切换发布版/调试版前先 `make clean`**：make 只看 `.c` 和 `.o` 的修改时间，
改了 `DEBUG` 变量它不知道，会提示 `'contact' is up to date` 而不重编。

`make` 只重编改动过的文件——改 `contact.h` 会连带重编所有依赖它的 `.o`，
所以依赖必须写全。

内存检查：

```bash
valgrind --leak-check=full ./contact
```

---

## 当前进度

- [x] `contact.h`：宏、枚举、`contact_t`、`contact_list_t`、函数声明
- [x] `contact_add`：动态数组 + 满则翻倍扩容
- [x] `contact_find`：按名字查找，返回下标
- [x] `contact_delete`：`memmove` 左移删除，维护置顶区边界
- [x] `contact_get`：返回指针供调用者改字段
- [x] `contact_pinned`：置顶 / 取消置顶（分区数组）
- [x] `contact_sort_common`：`qsort` + `cmp_name`，只排普通区
- [x] `menu.c`：菜单、输入、打印（原先全在 `main.c` 里）
- [x] `main.c` 瘦身：280 行 → 只剩 `main()`
- [x] `contact_save`：通讯录写到 `contact.txt`（菜单项 9）
- [x] `contact_load`：启动时从 `contact.txt` 读回来（`fgets` + `strtok`）
- [x] 自定义标签：添加时可设，修改菜单 `case 4` 可改（回车不改），空标签显示「暂无标签」
- [x] `Makefile`（含发布版 / 调试版两套开关：`make DEBUG=1`）
- [x] `#ifdef DEBUG`：调试版多打扩容地址、容量、置顶人数，发布版全部编译掉
- [x] 用 gdb 定位一个故意造出来的段错误（`make DEBUG_GDB=2` 可重现）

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

**修改标签是「覆盖」不是「叠加」**：先把 `p->tags = 0` 清空，再按输入 `|=` 置位。
如果修改时也直接用 `|=`，旧标签永远去不掉（`|=` 只有置位，没有清位）。

修改菜单里改标签用 `read_line` + `sscanf(buf, "%d %d %d", ...) == 3`：
直接回车 = 不改，少输或打错 = 打提示、标签原样保留。

**空标签显示「暂无标签」**：`print_contact` 和 `print_tags` 在 `tags == 0` 时都有兜底。

### 置顶为什么用「分区数组」，不用排序字段

最直接的想法是给每个人一个 `pinned` 标记，排序时优先。但那样 `qsort`
每次重排都要照顾这个字段，而且「取消置顶」没有明确的位置可回。

改成**把数组切成两段**：

```
items[0 .. pinned_count-1]     置顶区
items[pinned_count .. count-1] 普通区
```

只有一条边界 `pinned_count`：

- 置顶：把目标卡片挪到置顶区里，`pinned_count++`
- 取消置顶：挪回普通区，`pinned_count--`
- 排序：**只排普通区**（`qsort(&items[pinned_count], count - pinned_count, ...)`）

置顶区不参与排序，所以物理位置就是权威——不需要额外的比较逻辑。

**代价**：置顶 / 取消置顶是 O(n) 的挪动。通讯录几十个人，无所谓。

### 为什么把菜单拆到 `menu.c`

`main.c` 一开始有 280 行，里面混了三层东西：

| 层 | 干什么 | 现在在哪 |
|---|---|---|
| 控制 | 决定下一步调谁 | `main.c` |
| 表现 | 跟屏幕打交道 | `menu.c` |
| 数据 | 只动内存 | `contact.c` |

判据只有一条：**这个函数知不知道「屏幕」存在？**

- 调了 `printf` / `scanf` → 表现层
- 只碰 `contact_t` / `contact_list_t` → 数据层
- 只是在两者之间转发 → 控制层

拆开的好处是改动不会外溢：改显示格式碰不到数据层，改数据结构也碰不到界面。

`static` 在这里的取舍也清楚了：界面函数全关在 `main.c` 里当 `static`，
别的文件根本没法复用它。拆成 `menu.c` + `menu.h` 之后，声明和实现对上了，
头文件也分成两份：`contact.h` 只谈数据，`menu.h` 只谈界面。

**还没拆干净的**：`main.c` 里剩下的「字段截断」和「改名后重排」仍是数据规则，
等加载函数出现第二个调用方时再收。

### 文件格式为什么只写数据

`contact.txt` 长这样：

```
1
张三|13800138000|北京朝阳|zs@qq.com|28|0|3|同事|3
李四|13700137000|广州天河|ls@qq.com|31|1|1|舅舅|6
```

- **第一行：置顶了几个人**
- **从第二行起一人一行**，9 个字段按结构体顺序用 `|` 分隔

**为什么不写「姓名：」「电话：」这类标签**

1. 加载时每段前面挂着一串中文，得先剥掉才能用
2. 标签是**说明文字**，不是数据。哪天改了标签的写法，旧文件就读不出来了——
   数据一个字节没变，坏在「路标」上

**为什么必须存置顶人数**

数组顺序已经保住了「置顶区的排在前面」，但**边界在哪**只有 `pinned_count` 知道。
不存这个数，读回来所有人都是普通区。

**加载是怎么还原的**

`fopen(path, "r")` → `fgets` 读第一行，`atoi` 当 `pinned_count` →
循环 `fgets` 每行，`strtok(buf, "|")` 切 9 段 → 字符串字段 `strncpy`（长度 - 1）+
手动封 `'\0'`，数字字段 `atoi` → `contact_add` 追加回 `list`。
文件里的顺序原样保留，加载时**不排序**。

**已知限制**：

- 字段里如果出现 `|`，会把一行切错。目前没处理。
- 字段为空时（`...|同事||3`），`strtok` 会把连续的 `|` 合并成一个，
  空字段被吞掉 → 只切出 8 段，后面全部前移一格，不报错。目前也没处理。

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

### 5. 指针跨过一次 `realloc` 就作废了

`contact_get` 返回的指针，如果中间调用了 `contact_add`，就可能悬空：

```c
contact_t *p = contact_get(&list, "李四");
contact_add(&list, &newc);      /* 可能触发 realloc */
p->age = 35;                    /* ← 可能已经写到已释放的内存里 */
```

因为 `realloc` 有两条路，选哪条由内存分配器决定：

```
后面正好有空地  →  原地长大，返回同一个地址
后面装不下      →  找块新地，整块拷过去，老地址 free 掉
```

**实测**：4 → 8 时地址没变；4 → 100000 时换了地址。
同一份代码，换个环境、换个运行顺序，结果就不同。

valgrind 原文：

```
Invalid write of size 4
   Address 0x4aa01dc is 412 bytes inside a block of size 928 free'd
```

**「先存值、再写回」救不回来**：存的是值，指针里那个数字本身没变。

```c
contact_t tmp = *p;   /* 值确实保住了 */
*p = tmp;             /* 但 p 还是老地址 → 往已释放的块里写了 232 字节 */
```

**唯一补救是重新查一次**：`p = contact_get(&list, "李四");`

**规矩：拿到指针就立刻用完，中间不夹任何增删。**

### 6. 删除元素用 `memmove`，不用 `memcpy`

C 里没有「删除」，只有覆盖。删第 `i` 个 = 把 `i` 后面的一路往前挪一格：

```c
memmove(&list->items[i], &list->items[i+1],
        (list->count - i - 1) * sizeof(contact_t));
list->count--;
```

**为什么是 `memmove` 不是 `memcpy`**：两者地址范围重叠时，`memcpy` 从前往后
搬，会把还没搬走的数据先盖掉。

```
原始       0123456789ABC
memmove →  0012345678ABC   ✓
memcpy  →  0012345677ABC   ✗ '8' 被吃掉
```

**最坑的地方**：往另一个方向挪（`dest < src`）时 `memcpy` 碰巧是对的。
同一份代码换个方向就坏，测一次过了不代表没问题。

`gcc -Wall -Wextra -O2` 会给 `-Wrestrict` 警告指出重叠。

**第三个参数是字节数，不是元素个数**——和 `realloc` 同一个坑。

### 7. `pinned` 字段和 `pinned_count` 是两份说法，必须删一份

一开始 `contact_t` 里有 `int pinned`，`contact_list_t` 里有 `int pinned_count`。
**它们表达的是同一件事**：「这个人置顶了吗」=「他的下标 < `pinned_count` 吗」。

存两份的结果是**不同步**：

```
两次置顶后   pinned_count=2 : [0]王五 [1]李四 [2]张三 [3]赵六
删掉王五后   pinned_count=2 : [0]李四 [1]张三 [2]赵六
                            ↑ 还是 2，但置顶区只剩一个人
```

张三没置顶，却卡在置顶区里，**普通区排序永远排不到他**。

**修法**：删掉 `pinned` 字段，只留 `pinned_count` 一条边界；
`contact_delete` 里补一句——删掉的人如果在置顶区，边界减 1。

```c
if (i < list->pinned_count) {
    list->pinned_count--;
}
```

**只有「删」需要维护这条边界**：增人放末尾、改只改字段、查只读，都不动它。

### 8. `while (getchar() != '\n');` 在输入结束时死循环

`read_int` 里清空输入行的写法：

```c
while (getchar() != '\n');
```

**输入结束（EOF）时 `getchar()` 返回 `-1`，而 `-1` 永远不等于 `'\n'`，死循环。**

实测：

```
printf '' | ./app        →  卡死，3 秒打印菜单 620 万次
```

**删掉它更糟**：非法输入（`abc`）会一直留在缓冲区里，`scanf` 每轮都读到同一份
垃圾，同样死循环——只是从「静默卡死」变成「疯狂刷屏」。

**正确写法是改条件，不是删语句**：

```c
static void clear_line(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
        ;
}
```

用 `int ch` 不用 `char ch`：`EOF` 是 `-1`，无符号的 `char` 存不下它。

`read_int` 里两处、标签输入一处，共三处同一个问题——抽成一个函数共用。

### 9. 改了函数的返回值，所有调用方都得跟着改

`read_int` 的失败返回值从 `0` 改成 `-1`，但 main 里没改：

```c
if (!read_int(&choice)) continue;
```

```
成功返回  1  →  !1    = 0  →  不 continue  ✓
失败返回 -1  →  !(-1) = 0  →  也不 continue  ✗
```

**`-1` 在 C 里是「真」。** 失败时不 continue，直接往下用未初始化的 `choice`。

把 `int choice;` 改成 `int choice = 99;` 一测就露馅——它拿 99 进了 `switch`。
原来能退出，是因为栈上那块内存恰好残留着 `0`。

**修法**：`read_int` 用三态返回值，main 分别处理。

```c
/* 1=成功  0=输入非法（重来）  -1=输入结束（退出） */
static int read_int(int *out)
{
    int r = scanf("%d", out);
    clear_line();
    if (r == 1) return 1;
    return (r == EOF) ? -1 : 0;
}
```

`scanf` 自己的返回值就区分了两种失败：`0` 是读到东西但不是整数，
`EOF` 是输入结束。

**同一个坑还有个变种**：`contact_pinned` 的两个「什么都没做」分支，
一个返回 1 一个返回 2，main 用 `> 0` 一刀切，于是「取消一个从没置顶的人」
会显示「已取消置顶」。**接口分了档，调用方就必须按档判断。**

### 10. 中文排序是 UTF-8 字节序，不是拼音序

`strcmp` 比的是字节。UTF-8 下一个汉字 3 字节，字节值就是 Unicode 码点，
而码点按部首笔画排，不按拼音。

```
期望（拼音）：阿 张 赵 周
实际（字节）：周 张 赵 阿
```

`strcmp` 没做错，是「按拼音排序」这件事它根本不会。
要拼音序得另存一个排序键（拼音或首字母）字段。

### 11. 链接期 `undefined reference`：目标名写错 + 链接命令漏了 `.o`

拆分 `menu.c` 之后，编译过了、链接挂了：

```
cc                -c  menu.c  -o menu.o
gcc -Wall -Wextra main.o contact.o -o contact
ld.bfd: main.c:(.text+0x32): undefined reference to `show_menu'
```

**先认这是哪一类错**：

- 打头的是 `ld.bfd` —— **链接器**
- `main.c:(.text+0x32)` 是**代码区偏移量**，不是行号
- 关键词是 `undefined reference`，不是 `error:`

> 编译期 = 语法和声明对不对；链接期 = 找不找得到实现。

**然后看 make 打出来的命令，有两处不对**：

1. `cc` 不是 `gcc`，而且没有 `-Wall -Wextra`。自己写的每条命令都带这俩，
   这条没有 → **它不是我写的规则，是 make 的内置隐式规则顶上的**。
   原因是规则名敲成了 `menu,o`（逗号），make 找不到 `menu.o` 的规则就自己糊了一条。
2. 链接命令里只有 `main.o contact.o` —— `menu.o` 编出来了，却没交给链接器。

报错缺的 7 个函数（`show_menu` / `read_int` / `read_line` / `input_contact` /
`print_contact` / `print_all` / `read_int_optional`）**正好就是 `menu.c` 里那几个**，
对账一对就通了。

**教训：工具没按你写的规则跑（`cc` 替了 `gcc`），先回头对目标名，一个字符一个字符对。**

### 12. 依赖写错 → 陈旧的目标文件（stale `.o`）

`menu.o` 那行依赖写成了 `contact.c`：

```makefile
menu.o: contact.c menu.c menu.h     # ← 应该是 contact.h
```

`menu.c` 里 `#include` 的是 `contact.h`，它真正依赖的是头文件。

现在的后果不报错，但埋着雷：哪天改了 `contact.h` 里的 `contact_t`，
`main.o`、`contact.o` 会重编，**`menu.o` 不会**。三个 `.o` 对同一个结构体的
布局理解不一致，跑起来就是字段错位、越界读写。编译零警告，valgrind 也抓不到，
只有 `make clean` 重编才会「莫名其妙自己好了」。

**教训：依赖里列的不是「相关的文件」，而是「变了就必须重编的文件」。**

### 13. `strtok` 会把空字段吞掉

一行 `张三|138|北京||28|0|3|同事|9` 有 9 个字段，其中第 4 个是空的。
`strtok` 会把连续的 `|` 当成**一个**分隔符，空的那段不产生 token：

```
切出来只有 8 段：张三 / 138 / 北京 / 28 / 0 / 3 / 同事 / 9
第 9 次 strtok(NULL, "|") 返回 NULL
```

不报错，但后面全部前移一格：`email` 拿到 `"28"`、`sex` 拿到 `"3"`
（枚举只有 0/1，已经是非法值）。目前没处理，记在文件格式的已知限制里。

### 14. `strncpy` 被硬套到了 `int` / 枚举 / `unsigned` 字段上

写成了：

```c
strncpy(tmp.age = atoi(f5), f5, sizeof tmp.age - 1);
```

报错：

```
error: passing argument 1 of 'strncpy' makes pointer from integer without a cast
note:  expected 'char * restrict' but argument is of type 'int'
```

`tmp.age = atoi(f5)` 是个赋值表达式，结果类型是 `int`；
`strncpy` 第 1 个参数要的是 `char *`（字符缓冲区地址）。

数字字段直接赋值就行，**既不用 `strncpy` 也不用封口**：

```c
tmp.age      = atoi(f5);
tmp.sex      = (enum sex)atoi(f6);
tmp.relation = (enum relation)atoi(f7);
tmp.tags     = (unsigned)atoi(f9);
```

顺带记住 `strncpy` 的契约：`src` 长度 >= `n` 时**一个 `'\0'` 都不补**，
所以字符串字段要写 `sizeof x - 1` 再手动 `x[sizeof x - 1] = '\0'`。

### 15. `fopen` 改成 `"a"` 追加 → 每保存一次文件里就多一份

把 `contact_save` 的 `"w"` 改成 `"a"`，理由是「追加不会覆盖原数据」。
实测：3 个人的 `contact.txt` 连按两次保存，文件变成 **9 行**——
同样的 3 个人原样写了 3 遍。下次启动 `contact_load` 全读进来，人全重复。

`"w"` 是**整个通讯录全量重写**：内存里的 `list` 已经有全部数据，
不需要保留旧文件内容，旧文件就该被整个替换。

真怕「写到一半崩了旧文件也没了」，正确做法是**写临时文件再 `rename` 替换**
（`rename` 是原子操作），不是 `"a"`。当前项目用 `"w"` 就够。

### 16. 修改标签：`|=` 去不掉旧标签 + `scanf` 做不了「回车不改」

**问题一**：修改菜单里照着添加时的写法用 `|=` 置位，只能加不能减：
原来是 VIP+工作，输入 `0 0 0` 改完还是 VIP+工作。

**修法**：修改的语义是**覆盖**——先 `p->tags = 0;` 清空，再按三个 0/1 输入置位。

**问题二**：想支持「回车不改」，但 `scanf("%d %d %d", ...)` 不行：
`scanf` 会跳过空白（包括换行）一直等数字，只敲回车它不返回；
而且读完 3 个数字后会把回车留在输入缓冲区，后面的「新姓名」
`read_line` 读到空行，直接跳过姓名输入。

**修法**：和电话/年龄一样走「读一整行」的路子：

```c
read_line(buf, sizeof(buf));
if (buf[0] != '\0') {                       /* 空行 = 不改 */
    int v = 0, f = 0, w = 0;
    if (sscanf(buf, "%d %d %d", &v, &f, &w) == 3) {
        p->tags = 0;                        /* 先清空再覆盖 */
        if (v) p->tags |= TAG_VIP;
        if (f) p->tags |= TAG_FAMILY;
        if (w) p->tags |= TAG_WORK;
    } else {
        printf("输入格式不对，标签未修改\n");
    }
}
```

`sscanf` 返回**成功匹配的项数**：输入 `1 0` 返回 2（字符串到头了，它不会等），
输入 `abc` 返回 0，都不等于 3，进 `else` 不改标签——打错字不会误清旧标签。

**问题三**：新增的 `print_tags` 第一版函数体里调用了自己（`print_tags(p->tags)`），
是无限递归，且 `p` 在 `menu.c` 里不存在；`main.c` 调用时写了 `print_tags(tags)`，
编译报 `'tags' undeclared`。形参叫 `tags`，函数体里用 `tags` 判断三个位，
调用处传 `p->tags` 即可。

### 17. Makefile 加 `-DDEBUG` 两套版本时的三个坑

**坑一：`-c` 放进了 `CFLAGS`，链接命令也带了 `-c`**

```makefile
CFLAGS = -Wall -Wextra -c -g
contact: main.o contact.o menu.o
	$(CC) $(CFLAGS) -o $@ $^     # ← 这条命令也拿到 -c
```

`-c` 是 `compile only`（只编译不链接）。链接命令带 `-c` 后，gcc 不链接，
`main.o` 等被忽略，也不生成 `contact`：

```
gcc: warning: main.o: linker input file unused because linking not done
```

`-c` 只属于编译规则，不能放进 `CFLAGS` 给链接用。

**坑二：宏名对不上**

Makefile 写的是 `-DDEBUG_LOAD -DDEBUG_SAVE`，`contact.c` 里写的是
`#ifdef DEBUG` —— 宏名必须完全一致，否则包住的代码仍然被预处理删掉。

**坑三：`sizeof(list->capacity)` 不是容量**

`sizeof(list->capacity)` 算的是 `int` 占几个字节，永远是 4；要打容量数值
直接打 `list->capacity` 配 `%d`。之前 `%ls` 也是错的（`%ls` 是宽字符串格式），
`size_t` 要用 `%zu`。

**参数小抄**：`-c` = compile only（只编译不链接），`-o` = output（指定输出文件名，
编译和链接都能用），`-g` = 生成 gdb 用的调试信息，`-D名字` = 命令行上定义一个宏。
Makefile 写法不用背，记概念 + 会查 `man make` / GNU Make 手册即可。

### 18. gdb 定位故意造的段错误 + `-D` 与 `-g` 的两个坑

**埋雷与复现**

`main.c` 的 `case 8` 里有一块用 `#ifdef DEBUG_GDB` 包住的临时代码
`list.items = NULL;`（故意把动态数组指针置空）。平时 `make` / `make DEBUG=1`
都不会编进去；`make clean && make DEBUG_GDB=2` 才打开，用来复习 gdb。

为什么另开 `DEBUG_GDB` 不共用 `DEBUG`：`DEBUG=1` 会多打扩容地址、容量、
置顶人数等调试输出，练 gdb 时只想要段错误，不想被别的输出干扰。
两个 `#ifdef` 各管各的代码块。

**定位过程（四步法：bt → frame → print → 往上一帧）**

```
(gdb) run                  → 选 8
Program received signal SIGSEGV, Segmentation fault.
0x00005555555571d5 in print_contact (c=0x0, show_pinned=1) at menu.c:98
98    (c->relation <= REL_OTHER) ? rel_name[c->relation] : "?");

(gdb) bt
#0  0x00005555555571d5 in print_contact (c=0x0, show_pinned=1) at menu.c:98
#1  0x000055555555742c in print_all (list=0x7fffffffd960) at menu.c:122
#2  0x0000555555555b72 in main () at main.c:166
```

- `#0` 案发现场：`c=0x0`，崩在 `menu.c:98`
- `frame 1` → `print list->items` = `(contact_t *) 0x0`，`count=3`、`pinned_count=1`
  都正常 → 坏的是指针；`&list->items[0]` = `0x0 + 0` = `0x0`，正好等于 `c=0x0`
- `frame 2` → `print list.items` = `0x0` → 源头是 `main.c:163` 的 `list.items=NULL;`

**坑一：`CFLAGS += -DEBUG_GDB` 少写/错位了 `D`**

```
-DEBUG_GDB  →  gcc 拆成 -D + EBUG_GDB，定义了叫 EBUG_GDB 的宏，不报错
-DDEBUG_GDB →  -D + DEBUG_GDB，才是想要的
```

`-D` 是 define 选项，宏名紧跟其后连写。写成 `-DEBUG_GDB` 时 gcc 默默定义了
`EBUG_GDB`，代码里 `#ifdef DEBUG_GDB` 匹配不上 → `list.items=NULL;` 被预处理删掉
→ 选 8 不崩，看起来像"调试没写对"。

**坑二：`warning: Source file is more recent than executable.`**

编完 `contact` 后又改了 `main.c`，gdb 的行号表来自旧可执行文件，
而 `list` 读的是新源码，两边可能错位。看到这句就退出、重新 `make clean && make` 再进 gdb。

**`-g` 和 `-D` 不是一回事**：`-g` 让 gcc 生成调试信息（函数名、行号、变量名），
gdb 靠它；`-D名字` 是在命令行定义一个宏，与 gdb 无关。

---

## 参考

- 学习笔记：`notes/18-内存管理.md` 第四、十一节
- 宏与命令行 `-D`：`notes/17-宏与预处理器.md` 第五节
- Makefile 变量版：`notes/02-多文件编译与Makefile.md` 第八节
- gdb：`notes/03-gdb调试.md`、`notes/gdb指令速查.md`
