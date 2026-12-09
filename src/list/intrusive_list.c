/**
 * @file intrusive_list.c
 * @author quirkybrain
 * @brief 侵入式链表操作
 * @version 0.1
 * @date 2026-12-07
 */

#include <stdlib.h>
#include <stddef.h>

#include "containers/intrusive_list.h"

static void intrusive_node_add(
        IntrusiveNode* new_node,
        IntrusiveNode* prev,
        IntrusiveNode* next
) {
        new_node->next = next;
        new_node->prev = prev;
        prev->next = new_node;
        next->prev = new_node;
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

void intrusive_node_insert_before(IntrusiveNode* new_node, IntrusiveNode* target) {
        intrusive_node_add(new_node, target->prev, target);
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
        IntrusiveNode* new_node,
        IntrusiveList* head
) {
        intrusive_node_insert_before(new_node, head->next);
}

void intrusive_list_push_back(
        IntrusiveNode* new_node,
        IntrusiveList* head
) {
        intrusive_node_insert_before(new_node, head);
}

IntrusiveNode* intrusive_list_pop_front(IntrusiveList* head) {
        if (head->next == head && head->prev == head) {
                return NULL;
        }

        IntrusiveNode* node = head->next;
        intrusive_node_remove(node);
        return node;
}

IntrusiveNode* intrusive_list_pop_back(IntrusiveList* head) {
        if (head->next == head && head->prev == head) {
                return NULL;
        }

        IntrusiveNode* tail = head->prev;
        intrusive_node_remove(tail);
        return tail;
}

void intrusive_list_destroy(IntrusiveList* head) {
        IntrusiveNode* pos;
        IntrusiveNode* tmp;
        i_list_for_each_safe(pos, tmp, head) {
                intrusive_node_remove(pos);
        }

        free(head);
}