/**
 * @file intrusive_list.c
 * @author quirkybrain
 * @brief 侵入式链表操作
 * @version 0.1
 * @date 2026-12-07
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include <stdlib.h>
#include <stddef.h>

#include "containers/intrusive_list.h"

static void intrusive_node_add(
        IntrusiveNode* new,
        IntrusiveNode* prev,
        IntrusiveNode* next
) {
        new->next = next;
        new->prev = prev;
        prev->next = new;
        next->prev = new;
}

static void intrusive_node_delete(
        IntrusiveNode* prev,
        IntrusiveNode* next
) {
        prev->next = next;
        next->prev = prev;
}

void intrusive_node_init(IntrusiveNode* head) {
        head->next = head;
        head->prev = head;
}

void intrusive_node_insert_before(IntrusiveNode* new, IntrusiveNode* target) {
        intrusive_node_add(new, target->prev, target);
}

void intrusive_node_remove(IntrusiveNode* target) {
        intrusive_node_delete(target->prev, target->next);
        intrusive_node_init(target);
}

IntrusiveList* intrusive_list_create(void) {
        IntrusiveList* head = calloc(1, sizeof(IntrusiveNode));
        if (!head) {
                return NULL;
        }

        intrusive_node_init(head);
        return head;
}

void intrusive_list_push_front(
        IntrusiveNode* new,
        IntrusiveList* head
) {
        intrusive_node_insert_before(new, head->next);
}

void intrusive_list_push_back(
        IntrusiveNode* new,
        IntrusiveList* head
) {
        intrusive_node_insert_before(new, head);
}

void intrusive_list_pop_front(IntrusiveList* head) {
        intrusive_node_remove(head->next);
}

void intrusive_list_pop_back(IntrusiveList* head) {
        IntrusiveNode* tail = head->prev;
        intrusive_node_remove(tail);
}
