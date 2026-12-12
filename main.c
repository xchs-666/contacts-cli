#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "contact.h"

/* ---------- 小工具：读一整行，去掉换行 ---------- */
static int read_line(char *buf, size_t size)
{
    if (fgets(buf, (int)size, stdin) == NULL) return 0;
    buf[strcspn(buf, "\n")] = '\0';
    return 1;
}

/* 把当前输入行剩余部分扔掉，直到换行或输入结束 */
static void clear_line(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
        ;
}


/* 读一个整数。返回 1=成功，0=输入非法，-1=输入结束(EOF) */
static int read_int(int *out)
{
    int r = scanf("%d", out);
    clear_line();                    /* 无论成败，清掉这一行剩下的 */
    if (r == 1) return 1;
    return (r == EOF) ? -1 : 0;
}

/* 读可选的整数：直接回车返回 0（表示不改），否则写入 *out 返回 1 */
static int read_int_optional(int *out)
{
    char buf[32];
    if (!read_line(buf, sizeof(buf))) return 0;
    if (buf[0] == '\0') return 0;    // 空行 = 不改
    *out = atoi(buf);
    return 1;
}


/* ---------- 输入一个完整联系人 ---------- */
static void input_contact(contact_t *c)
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
static void print_contact(const contact_t *c, int show_pinned)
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
    if (c->address[0]) printf(" 地址:%s", c->address);
    if (c->email[0])   printf(" 邮箱:%s", c->email);
    printf("\n");
}

/* ---------- 打印全部（置顶区 + 普通区） ---------- */
static void print_all(contact_list_t *list)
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

/* ---------- 菜单 ---------- */
static void show_menu(void)
{
    printf("\n===== 通讯录 =====\n"
           "1. 添加        2. 查找\n"
           "3. 删除        4. 修改\n"
           "5. 置顶        6. 取消置顶\n"
           "7. 排序普通区  8. 显示全部\n"
           "0. 退出\n"
           "请选择: ");
}

int main(void)
{
    contact_list_t list = {0};
    int choice;

    while (1) {
        show_menu();
        
        int r = read_int(&choice);
        if (r == -1) break;       /* 输入结束，退出 */
        if (r == 0) continue;     /* 输入非法，重新显示菜单 */
        
        if (choice == 0) break;

        switch (choice) {
        case 1: {                              /* 添加 */
            contact_t c;
            input_contact(&c);
            if (contact_add(&list, &c) == 0)
                printf("添加成功，共 %d 条\n", list.count);
            else
                printf("添加失败（内存不足）\n");
            break;
        }

        case 2: {                              /* 查找 */
            char name[NAME_LEN];
            printf("姓名: ");
            read_line(name, sizeof(name));

            int idx = contact_find(&list, name);
            if (idx >= 0) print_contact(&list.items[idx], idx < list.pinned_count);
            else          printf("未找到\n");
            break;
        }

        case 3: {                              /* 删除 */
            char name[NAME_LEN];
            printf("要删除的姓名: ");
            read_line(name, sizeof(name));

            if (contact_delete(&list, name) > 0) {
                contact_sort_common(&list);    // 删完排一次，保持有序
                printf("已删除，剩余 %d 条\n", list.count);
            } else {
                printf("未找到\n");
            }
            break;
        }

        case 4: {                              /* 修改（只改想改的字段） */
            char name[NAME_LEN];
            printf("要修改的姓名: ");
            read_line(name, sizeof(name));

            contact_t *p = contact_get(&list, name);
            if (p == NULL) { printf("未找到\n"); break; }

            printf("当前电话: %s\n", p->phone);
            char buf[64];

            printf("新电话（回车不改）: ");
            read_line(buf, sizeof(buf));
            if (buf[0]) {
                strncpy(p->phone, buf, sizeof(p->phone) - 1);
                p->phone[sizeof(p->phone) - 1] = '\0';
            }

            printf("新地址（回车不改）: ");
            read_line(buf, sizeof(buf));
            if (buf[0]) {
                strncpy(p->address, buf, sizeof(p->address) - 1);
                p->address[sizeof(p->address) - 1] = '\0';
            }

            printf("新邮箱（回车不改）: ");
            read_line(buf, sizeof(buf));
            if (buf[0]) {
                strncpy(p->email, buf, sizeof(p->email) - 1);
                p->email[sizeof(p->email) - 1] = '\0';
            }

            int v;
            printf("新年龄（回车不改）: ");
            if (read_int_optional(&v)) p->age = v;

            printf("新姓名（回车不改）: ");
            read_line(buf, sizeof(buf));
            if (buf[0]) {
                strncpy(p->name, buf, sizeof(p->name) - 1);
                p->name[sizeof(p->name) - 1] = '\0';
                contact_sort_common(&list);    // 改了名字，普通区重排
            }

            printf("修改完成\n");
            break;
        }

        case 5: {                              /* 置顶 */
            char name[NAME_LEN];
            printf("要置顶的姓名: ");
            read_line(name, sizeof(name));
            
            int r = contact_pinned(&list, name, 1);
            if (r == 1)      printf("已置顶\n");
            else if (r == 2) printf("本来就是置顶的\n");
            else             printf("未找到\n");
            break;
        }

        case 6: {                              /* 取消置顶 */
            char name[NAME_LEN];
            printf("要取消置顶的姓名: ");
            read_line(name, sizeof(name));
            
            int r = contact_pinned(&list, name, 0);
            if (r == 1)      printf("已取消置顶\n");
            else if (r == 2) printf("这个人本来就没置顶\n");
            else             printf("未找到\n");
            break;
        }

        case 7:                                /* 排序普通区 */
            if (contact_sort_common(&list) > 0)
                printf("普通区已按首字母排序\n");
            else
                printf("排序失败\n");
            break;

        case 8:
            print_all(&list);
            break;

        default:
            printf("无效选项\n");
        }
    }

    free(list.items);                          // 释放列表内存
    return 0;
}
