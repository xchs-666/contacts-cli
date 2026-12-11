#include"contact.h"
#include<stdio.h>
#include<stdlib.h>

int contact_add(contact_list_t *list, const contact_t *c){
  if(list->count == list->capacity){
    int new_cap = (list->capacity == 0) ? 4 : list->capacity*2;
    
    contact_t *q = realloc(list->items,new_cap*sizeof(contact_t));
    
    if(q==NULL) return -1;
    
    list->items = q;
    list->capacity = new_cap;
  }
  
  list->items[list->count]=*c;  //接收信息
  list->count++;
    
  
  return 0;
}
