#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "contact.h"
#include "menu.h"

/* ---------- 小工具：读一整行，去掉换行 ---------- */
int read_line(char *buf, size_t size)
{
    if (fgets(buf, (int)size, stdin) == NULL) return 0;
    buf[strcspn(buf, "\n")] = '\0';
    return 1;
}

/* 把当前输入行剩余部分扔掉，直到换行或输入结束 */
void clear_line(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
        ;
}


/* 读一个整数。返回 1=成功，0=输入非法，-1=输入结束(EOF) */
int read_int(int *out)
{
    int r = scanf("%d", out);
    clear_line();                    /* 无论成败，清掉这一行剩下的 */
    if (r == 1) return 1;
    return (r == EOF) ? -1 : 0;
}

/* 读可选的整数：直接回车返回 0（表示不改），否则写入 *out 返回 1 */
int read_int_optional(int *out)
{
    char buf[32];
    if (!read_line(buf, sizeof(buf))) return 0;
    if (buf[0] == '\0') return 0;    // 空行 = 不改
    *out = atoi(buf);
    return 1;
}


/* ---------- 输入一个完整联系人 ---------- */
void input_contact(contact_t *c)
{
    memset(c, 0, sizeof(*c));

    printf("姓名: ");
    read_line(c->name, sizeof(c->name));

    printf("电话: ");
    read_line(c->phone, sizeof(c->phone));

    printf("地址: ");
    read_line(c->address, sizeof(c->address));

    printf("邮箱: ");
    read_line(c->email, sizeof(c->email));

    printf("年龄: ");
    int age = 0;
    if (read_int(&age)) c->age = age;

    printf("性别 (0=男 1=女): ");
    int sex = 0;
    if (read_int(&sex) && (sex == 0 || sex == 1))
        c->sex = (enum sex)sex;

    printf("关系 (0家人 1朋友 2同学 3同事 4其他): ");
    int rel = 0;
    if (read_int(&rel) && rel >= REL_FAMILY && rel <= REL_OTHER)
        c->relation = (enum relation)rel;

    printf("关系备注（可空）: ");
    read_line(c->relation_note, sizeof(c->relation_note));

    /* 标签：用位或组合，输入一组 0/1 分别代表 VIP/家人/工作 */
    printf("标签输入（0/1 依次表示 VIP 家人 工作，用空格分隔）: ");
    int vip = 0, fam = 0, work = 0;
    if (scanf("%d %d %d", &vip, &fam, &work) == 3) {
        if (vip)  c->tags |= TAG_VIP;
        if (fam)  c->tags |= TAG_FAMILY;
        if (work) c->tags |= TAG_WORK;
    }
    clear_line();                        // 清掉本行剩余
}

/* ---------- 打印一个人 ---------- */
void print_contact(const contact_t *c, int show_pinned)
{
    static const char *rel_name[] = {"家人","朋友","同学","同事","其他"};

    printf("%s[%s] 电话:%s 年龄:%d 性别:%s 关系:%s",
           show_pinned ? "★ " : "",
           c->name, c->phone, c->age,
           c->sex == SEX_MALE ? "男" : "女",
           (c->relation <= REL_OTHER) ? rel_name[c->relation] : "?");

    if (c->relation_note[0]) printf("(%s)", c->relation_note);

    printf(" 标签:");
    if (c->tags & TAG_VIP)    printf("VIP ");
    if (c->tags & TAG_FAMILY) printf("家人 ");
    if (c->tags & TAG_WORK)   printf("工作 ");
    if (c->tags == 0)         printf("暂无标签");
    
    if (c->address[0]) printf(" 地址:%s", c->address);
    if (c->email[0])   printf(" 邮箱:%s", c->email);
    printf("\n");
}

/* ---------- 打印全部（置顶区 + 普通区） ---------- */
void print_all(contact_list_t *list)
{
    if (list->count == 0) { printf("（空）\n"); return; }

    int pc = list->pinned_count;
    if (pc > 0) {
        printf("----- 置顶区 -----\n");
        for (int i = 0; i < pc; i++)
            print_contact(&list->items[i], 1);
    }
    if (list->count - pc > 0) {
        printf("----- 普通区 -----\n");
        for (int i = pc; i < list->count; i++)
            print_contact(&list->items[i], 0);
    }
}

/* ---------- 打印原标签 ---------- */
void print_tags(unsigned tags){
    printf("当前标签:\n");
    if (tags & TAG_VIP)    printf("VIP\n");
    if (tags & TAG_FAMILY) printf("家人\n");
    if (tags & TAG_WORK)   printf("工作\n");
    if (tags == 0)         printf("暂无标签\n");
}

/* ---------- 菜单 ---------- */
void show_menu(void)
{
    printf("\n===== 通讯录 =====\n"
           "1. 添加         2. 查找\n"
           "3. 删除         4. 修改\n"
           "5. 置顶         6. 取消置顶\n"
           "7. 排序普通区    8. 显示全部\n"
           "9. 保存         0. 退出\n"
           "请选择: ");
}


