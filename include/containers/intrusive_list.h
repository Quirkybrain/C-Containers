/**
 * @file intrusive_list.h
 * @author quirkybrain
 * @brief 侵入式链表内部操作声明
 * @version 0.1
 * @date 2026-12-07
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#ifndef INTRUSIVE_LIST_H_
#define INTRUSIVE_LIST_H_

#define I_NodeInit(node) intrusive_node_init(node)

#define I_ListCreate(name) \
        IntrusiveList* name = intrusive_list_create()

typedef struct IntrusiveNode {
        struct IntrusiveNode* next;
        struct IntrusiveNode* prev;
} IntrusiveNode;

typedef struct IntrusiveNode IntrusiveList;

void intrusive_node_init(IntrusiveNode* head);
void intrusive_node_insert_before(IntrusiveNode* new, IntrusiveNode* target);
void intrusive_node_remove(IntrusiveNode* target);
IntrusiveList* intrusive_list_create(void);
void intrusive_list_push_front(IntrusiveNode* new, IntrusiveList* head);
void intrusive_list_push_back(IntrusiveNode* new, IntrusiveList* head);
void intrusive_list_pop_front(IntrusiveList* head);
void intrusive_list_pop_back(IntrusiveList* head);

#endif
