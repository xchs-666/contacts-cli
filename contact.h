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
  
  int pinned;     //1 = 置顶，0 = 普通排序
  unsigned tags;  //标记位，一个人可以有多个标签
}contact_t;

typedef struct{
  contact_t *items;     //代表contact_t的序号地址
  int        count;     //当下装了多少
  int        capacity;  //最多能装多少
}contact_list_t;

/* 往通讯录末尾添加一个联系人。成功返回 0，失败返回 -1 */
//功能：查看列表是否满，满了就扩容list，然后count加1；接收外部传入的联系人全部信息
int contact_add(contact_list_t *list, const contact_t *c);

/* 按名字查找。找到返回下标（0 起），找不到返回 -1 */
//功能：接受外部输入的name，去list查找是否有相同的
int contact_find(contact_list_t *list, const char *name);

#endif
