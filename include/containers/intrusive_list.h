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

#include "containers/container_of.h"

#define i_list_entry(ptr, type, member) \
        container_of((ptr), type, member)

#define i_list_for_each(pos, head)      \
        for ((pos) = (head)->next;      \
             (pos) != (head);           \
             (pos) = (pos)->next)

#define i_list_for_each_reverse(pos, head)    \
        for ((pos) = (head)->prev;      \
             (pos) != (head);           \
             (pos) = (pos)->prev)

#define i_list_for_each_safe(pos, tmp, head)    \
        for ((pos) = (head)->next,              \
             (tmp) = (pos)->next;               \
             (pos) != (head);                   \
             (pos) = (tmp),                     \
             (tmp) = (tmp)->next)

#define i_list_for_each_safe_reverse(pos, tmp, head)  \
        for ((pos) = (head)->prev,              \
             (tmp) = (pos)->prev;               \
             (pos) != (head);                   \
             (pos) = (tmp),                     \
             (tmp) = (tmp)->prev)

#define i_list_for_each_entry(current, member, head)                                                                 \
        for ((current) = i_list_entry((head)->next, typeof(*(current)), member);                        \
             &((current)->member) != (head);                                                            \
             (current) = i_list_entry( ((current)->member).next, typeof(*(current)), member))

#define i_list_for_each_entry_reverse(current, member, head)                                                               \
        for ((current) = i_list_entry((head)->prev, typeof(*(current)), member);                        \
             &((current)->member) != (head);                                                            \
             (current) = i_list_entry( ((current)->member).prev, typeof(*(current)), member))

typedef struct IntrusiveNode {
        struct IntrusiveNode* next;
        struct IntrusiveNode* prev;
} IntrusiveNode;

typedef struct IntrusiveNode IntrusiveList;

void intrusive_node_init(IntrusiveNode* head);
void intrusive_node_insert_before(IntrusiveNode* new_node, IntrusiveNode* target);
void intrusive_node_remove(IntrusiveNode* target);
IntrusiveList* intrusive_list_create(void);
void intrusive_list_push_front(IntrusiveNode* new_node, IntrusiveList* head);
void intrusive_list_push_back(IntrusiveNode* new_node, IntrusiveList* head);
void intrusive_list_pop_front(IntrusiveList* head);
void intrusive_list_pop_back(IntrusiveList* head);
void intrusive_list_destroy(IntrusiveList* head);

#endif
