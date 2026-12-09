/**
 * @file intrusive_list_iterator.h
 * @author quirkybrain
 * @brief 侵入式双向链表迭代器
 * @version 0.1
 * @date 2026-12-08
 */

#ifndef INTRUSIVE_LIST_ITERATOR_H_
#define INTRUSIVE_LIST_ITERATOR_H_

#include <stddef.h>

#include "containers/intrusive_list.h"

typedef struct IntrusiveIter {
        IntrusiveList* head;
        IntrusiveNode* current;
        IntrusiveNode* returned; 
} IntrusiveIter;

static inline IntrusiveIter intrusive_iter_begin(IntrusiveList* list) {
        return (IntrusiveIter){
                .current = list->next,
                .head = list,
                .returned = NULL
        };
}

static inline IntrusiveIter intrusive_iter_end(IntrusiveList* list) {
        return (IntrusiveIter){
                .current = list,
                .head = list,
                .returned = NULL
        };
}

static inline int intrusive_iter_has_next(const IntrusiveIter* iter) {
        return iter->current != iter->head;
}

static inline int intrusive_iter_has_prev(const IntrusiveIter* iter) {
        return iter->current->prev != iter->head;
}

static inline IntrusiveNode* intrusive_iter_next(IntrusiveIter* iter) {
        if (!intrusive_iter_has_next(iter)) {
                return NULL;
        }

        IntrusiveNode* node = iter->current;

        iter->current = iter->current->next;
        iter->returned = node;

        return node;
}

static inline IntrusiveNode* intrusive_iter_prev(IntrusiveIter* iter) {
        if (!intrusive_iter_has_prev(iter)) {
                return NULL;
        }

        iter->current = iter->current->prev;
        iter->returned = iter->current;

        return iter->current;
}

static inline IntrusiveNode* intrusive_iter_remove(IntrusiveIter* iter) {
        IntrusiveNode* node = iter->returned;

        if (node == NULL) {
                return NULL;
        }

        if (node == iter->current) {
                iter->current = node->next;
        }

        intrusive_node_remove(node);
        iter->returned = NULL;
        
        return node;
}

#endif
