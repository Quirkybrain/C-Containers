/**
 * @file cdlist.h
 * @author quirkybrain
 * @brief 循环双向链表内部操作声明
 * @version 0.1
 * @date 2026-12-09
 */

#ifndef CD_LIST_H_
#define CD_LIST_H_

#include "containers/list.h"

static  ListElemResult          cdlist_pop_front  (List* self);

static  ListElemResult          cdlist_pop_back   (List* self);

static  ListErrorCode           cdlist_destroy    (List* self);

static  ListErrorCode           cdlist_push_front (List* self, const void* elem);

static  ListErrorCode           cdlist_push_back  (List* self, const void* elem);

static  ListErrorCode           cdlist_remove     (List* self, const size_t index);

static  R_ListElemResult        cdlist_get        (const List* self, const size_t index);

static  ListIndexResult         cdlist_index_of   (const List* self, const void* target);

#endif
