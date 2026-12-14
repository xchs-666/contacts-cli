#ifndef CONTACT_H
#define CONTACT_H

#define NAME_LEN      32
#define PHONE_LEN     20
#define ADDRESS_LEN   64
#define EMAIL_LEN     64
#define REL_NOTE_LEN  32

#define TAG_VIP     0x01  //0000 0001
#define TAG_FAMILY  0x02  //0000 0010
#define TAG_WORK    0x04  //0000 0100

enum sex{
  SEX_MALE,
  SEX_FEMALE
};

enum relation{
  REL_FAMILY,     //家人
  REL_FRIEND,     //朋友
  REL_CLASSMATE,  //同学
  REL_WORK,       //同事
  REL_OTHER       //其他
};

typedef struct{
  char name[NAME_LEN];
  char phone[PHONE_LEN];
  char address[ADDRESS_LEN];
  char email[EMAIL_LEN];
  
  int age;
  
  enum sex      sex;
  enum relation relation;
  char relation_note[REL_NOTE_LEN];  //自定义关系标签
  
  unsigned tags;  //标记位，一个人可以有多个标签
}contact_t;

typedef struct{
  contact_t *items;         //代表contact_t的序号地址
  int        count;         //当下装了多少
  int        capacity;      //最多能装多少
  int        pinned_count;  //前面 [0, pinned_count) 是置顶区
}contact_list_t;

/* 往通讯录末尾添加一个联系人。成功返回 0，失败返回 -1 */
//功能：查看列表是否满，满了就扩容list，然后count加1；接收外部传入的联系人全部信息
int contact_add(contact_list_t *list, const contact_t *c);

/* 按名字查找。找到返回下标（0 起），找不到返回 -1 */
//功能：外部输入的name，去list查找是否有相同的
int contact_find(contact_list_t *list, const char *name);

/* 往通讯录删除一个联系人。成功返回 1，失败返回 -1 */
int contact_delete(contact_list_t *list, const char *name);


/* 往通讯录修改一个联系人。成功返回 &list->items[i]，失败返回 NULL */
//功能：外部输入的name，去list查找，返回对应卡片的地址供修改
//注意：这个地址只在【下次加人/删人之前】有效。contact_add 可能触发扩容
//      realloc 一搬家，老地址就悬空了，再改就是往已释放的内存里写
contact_t *contact_get(contact_list_t *list, const char *name);


//普通区排序函数,排序成功返回1、失败返回-1
int contact_sort_common(contact_list_t *list);

//置顶：划定一个置顶区，取消置顶放回普通区，失败返回-1，什么都没有做返回2
int contact_pinned(contact_list_t *list, const char *name,int pinned);


//保存
int contact_save(contact_list_t *list, const char *path);

//加载
int contact_load(contact_list_t *list, const char *path);

#endif
