#ifndef MENU_H
#define MENU_H

/* ---------- 小工具：读一整行，去掉换行 ---------- */
int read_line(char *buf, size_t size);


/* 把当前输入行剩余部分扔掉，直到换行或输入结束 */
void clear_line(void);


/* 读一个整数。返回 1=成功，0=输入非法，-1=输入结束(EOF) */
int read_int(int *out);


/* 读可选的整数：直接回车返回 0（表示不改），否则写入 *out 返回 1 */
int read_int_optional(int *out);


/* ---------- 输入一个完整联系人 ---------- */
void input_contact(contact_t *c);


/* ---------- 打印一个人 ---------- */
void print_contact(const contact_t *c, int show_pinned);


/* ---------- 打印全部（置顶区 + 普通区） ---------- */
void print_all(contact_list_t *list);

/* ---------- 打印原标签 ---------- */
void print_tags(unsigned tags);

/* ---------- 菜单 ---------- */
void show_menu(void);



#endif
