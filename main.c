#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "contact.h"
#include "menu.h"

int main(void)
{
    contact_list_t list = {0};
    contact_load(&list, "contact.txt");
    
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
            
            
            print_tags(p->tags);
            printf("新标签输入（0/1 依次表示 VIP 家人 工作，用空格分隔，回车不改）: ");
            read_line(buf, sizeof(buf));
            
            if (buf[0] != '\0'){    //确保回车不更改
                int new_vip = 0, new_fam = 0, new_work = 0;
                if (sscanf(buf, "%d %d %d", &new_vip, &new_fam, &new_work) == 3) {
                    p->tags =0;
                    if (new_vip)  p->tags |= TAG_VIP;
                    if (new_fam)  p->tags |= TAG_FAMILY;
                    if (new_work) p->tags |= TAG_WORK;
                }else{
                    printf("输入格式不对，标签未修改\n");
                }
            }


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

        case 7:{                                /* 排序普通区 */
            if (contact_sort_common(&list) > 0)
                printf("普通区已按首字母排序\n");
            else
                printf("排序失败\n");
            break;
        }

        case 8:{
            
            //故意制造段错误
            #ifdef DEBUG_GDB
            list.items=NULL;
            #endif
            
            print_all(&list);
            break;
        }
            
        case 9:{
            int ret = contact_save(&list, "contact.txt");
            if(ret==1)
                printf("通讯录已保存到contact.txt\n");
            else
                printf("保存失败！请检查磁盘空间或文件权限！\n");
            break;
        }

        default:
            printf("无效选项\n");
        }
    }

    free(list.items);                          // 释放列表内存
    return 0;
}
