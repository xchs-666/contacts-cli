#include"contact.h"
#include<stdio.h>
#include<stdlib.h>
#include<string.h>

//首字母比较函数
int cmp_name(const void *a, const void *b){
    const contact_t *x = a;
    const contact_t *y = b;
    return strcmp(x->name, y->name);
}


int contact_add(contact_list_t *list, const contact_t *c){
  if(list->count == list->capacity){
    int new_cap = (list->capacity == 0) ? 4 : list->capacity*2;
    
    contact_t *q = realloc(list->items,new_cap*sizeof(contact_t));
    
    if(q==NULL) return -1;
    
    list->items = q;            //更新扩容地址
    list->capacity = new_cap;   //更新最大容量
  }
  
  list->items[list->count]=*c;  //接收信息
  list->count++;
    
  #ifdef DEBUG
    printf("调试扩容地址：%p\n",(void *)list->items);
    printf("调试扩容容量：%d\n",list->capacity);
  #endif
  
  return 0;
}


int contact_find(contact_list_t *list, const char *name){
    for(int i=0;i < list->count;i++){
	if(strcmp(list->items[i].name, name)==0){
	    return i;
	}
    }
    return -1;
}

int contact_delete(contact_list_t *list, const char *name){
    for(int i=0;i < list->count;i++){
	if(strcmp(list->items[i].name, name)==0){
	    //标准库实现移位
	    memmove(&list->items[i], &list->items[i+1], (list->count-i-1)*sizeof(contact_t));	
	    list->count--;
	    
	    if(i < list->pinned_count){ //删除置顶区的人信息，list通过pinned_count判断区域
	        list->pinned_count--;
	    }
	    
	    return 1;
        }
    }
    return -1;
}

contact_t *contact_get(contact_list_t *list, const char *name){
    for(int i=0;i < list->count;i++){
        if(strcmp(list->items[i].name, name)==0){
            return &list->items[i];   //用户指定修改
        }
    }
    return NULL;
}



//普通区排序函数
int contact_sort_common(contact_list_t *list){
    int n = list->count - list->pinned_count; //算出普通区的个数
    if(n<=1) return 1;
    
    qsort(&list->items[list->pinned_count], n, sizeof(contact_t), cmp_name);
    return 1;
}

//置顶函数
int contact_pinned(contact_list_t *list, const char *name,int pinned){
    /* 1. 找下标 */
    int i = -1;
    for (int k = 0; k < list->count; k++) {
        if (strcmp(list->items[k].name, name) == 0) {
            i = k;
            break;
        }
    }
    if (i < 0) return -1;                      // 没找到
    if (i <  list->pinned_count && pinned)  return 2;  // 已置顶，幂等
    if (i >= list->pinned_count && !pinned) return 2;  // 未置顶，幂等

    contact_t tmp = list->items[i];           // 先把目标值存起来

    if (pinned) {                             /* ---- 指定：移到置顶区末尾 ---- */
        /* 把 [pinned_count, i-1] 逐个后移一格，腾出 pinned_count 位置 */
        for (int j = i; j > list->pinned_count; j--) {
            list->items[j] = list->items[j - 1];
        }
        list->items[list->pinned_count] = tmp;   // 放到置顶区最后
        list->pinned_count++;
    } else {                                  /* ---- 取消：移到置顶区末尾之后 ---- */
        /* 把 [i+1, pinned_count-1] 逐个前移一格，填掉空位 */
        for (int j = i; j < list->pinned_count - 1; j++) {
            list->items[j] = list->items[j + 1];
        }
        list->items[list->pinned_count - 1] = tmp;   // 放到置顶区末尾
        list->pinned_count--;
        
        contact_sort_common(list);
    }
    return 1;
}


//保存：
int contact_save(contact_list_t *list, const char *path){
      /* 1. 打开文件，拿到 FILE *fp */
      FILE *fp = fopen(path,"w");
      
      /* 2. fp 是 NULL 就返回失败 —— fopen 失败时就是 NULL */
      if(fp==NULL){
          perror("文档创建失败");
          return -1;
      }

      /* 3. 第一行写：一共置顶了几个人 */
      fprintf(fp, "%d\n", list->pinned_count);

      /* 4. 从 0 循环到 count-1，每个人写一行 */
      for (int i=0;i < list->count;i++){
          const contact_t *c = &list->items[i];
          fprintf(fp, "%s|%s|%s|%s|%d|%d|%d|%s|%u\n",c->name,c->phone,c->address,c->email,c->age,(int)c->sex,(int)c->relation,c->relation_note,c->tags);
      }

      /* 5. 关闭文件 */
      fclose(fp);

      /* 6. 返回成功 */
      return 1;
}

//加载
int contact_load(contact_list_t *list, const char *path){
    char buf[256];
    
    FILE *fp = fopen(path, "r");
    
    if(fp==NULL) return -1;
    
    if (fgets(buf, sizeof buf, fp) == NULL) {   /* 连第一行都没有 */
        fclose(fp);
        return -1;
    }
    list->pinned_count = atoi(buf);             /* 第一行：置顶人数 */
    
    #ifdef DEBUG
        printf("调试置顶人数：%d\n",list->pinned_count);
    #endif
    
    while(fgets(buf, sizeof buf, fp) != NULL){
        char *f1 = strtok(buf , "|");
        char *f2 = strtok(NULL, "|");
        char *f3 = strtok(NULL, "|");
        char *f4 = strtok(NULL, "|");
        char *f5 = strtok(NULL, "|");
        char *f6 = strtok(NULL, "|");
        char *f7 = strtok(NULL, "|");
        char *f8 = strtok(NULL, "|");
        char *f9 = strtok(NULL, "|");
        
        contact_t tmp;
        
        strncpy(tmp.name, f1, sizeof tmp.name - 1);   /* 只拷 size-1 个 */
        strncpy(tmp.phone, f2, sizeof tmp.phone - 1);
        strncpy(tmp.address, f3, sizeof tmp.address - 1);
        strncpy(tmp.email, f4, sizeof tmp.email - 1);
        strncpy(tmp.relation_note, f8, sizeof tmp.relation_note - 1);
        
        /* 5 个字符串：封口 + strncpy*/
        tmp.name[sizeof tmp.name - 1] = '\0';         /* 手动封口 */
        tmp.phone[sizeof tmp.phone - 1] = '\0';
        tmp.address[sizeof tmp.address - 1] = '\0';
        tmp.email[sizeof tmp.email - 1] = '\0';
        tmp.relation_note[sizeof tmp.relation_note - 1] = '\0';
        
        tmp.age      = atoi(f5);
        tmp.sex      = (enum sex)atoi(f6);
        tmp.relation = (enum relation)atoi(f7);
        tmp.tags     = (unsigned)atoi(f9);

        if (contact_add(list, &tmp) != 0) { fclose(fp); return -1; }
    }

    /* 关闭文件 */
    fclose(fp);
    
    /* 返回成功 */
    return 1;

}
