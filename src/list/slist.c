/**
 * @file slist.c
 * @author quirkybrain
 * @brief 单链表操作
 * @version 0.1
 * @date 2026-10-21
 */

#include <stdlib.h>

#include "slist.h"
#include "list_internal.h"
#include "containers/container_of.h"

/**
 * @brief 节点保存元素数据及下一个节点的位置
 */
typedef struct SNode {
        void*         data; /**< 元素数据 */
        struct SNode* next; /**< 下一个节点 */
} SNode;

/**
 * @brief 单链表在通用接口之外保存头尾节点
 * @details 空链表的 head、tail 均为 NULL；非空时 tail->next 为 NULL。
 */
typedef struct SList {
        List   base; /**< 通用链表接口 */
        SNode* head; /**< 头节点 */
        SNode* tail; /**< 尾节点 */
} SList;

/**
 * @brief 单链表操作接口实现
 */
static const ListVtbl SLIST_VTBL = {
        .get        = slist_get,
        .index_of   = slist_index_of,
        .push_front = slist_push_front,
        .push_back  = slist_push_back,
        .remove     = slist_remove,
        .pop_front  = slist_pop_front,
        .pop_back   = slist_pop_back,
        .destroy    = slist_destroy
};

/**
 * @brief 摘除并释放节点及其元素，更新头尾指针和元素数量
 * @param self 节点所属的单链表
 * @param prev 前驱节点；current 为首节点时为 NULL
 * @param current 待删除的有效节点
 * @param next current 的后继节点；current 为尾节点时为 NULL
 */
static inline void slist_node_free(
        SList* self,
        SNode* prev,
        SNode* current,
        SNode* next
) {
        /* 从链表摘除节点，同时维护头尾指针。 */
        if (prev) {
                prev->next = next;
        } else {
                self->head = next;
        }

        if (!next) {
                self->tail = prev;
        }

        /* 先清理元素内部资源，再释放元素存储和节点。 */
        if (self->base.ops && self->base.ops->drop) {
                self->base.ops->drop(current->data);
        }

        free(current->data);
        free(current);
        self->base.size--;
}

ListCreateResult slist_create(
        size_t elem_size,
        const ListTypeOps* ops
) {
        /* 检查元素大小和必需的类型操作并返回相应错误码 */
        if (elem_size <= 0) {
                return (ListCreateResult){
                        .code = LIST_INVALID_ELEM_SIZE,
                        .list = NULL
                };
        }
        if (!ops) {
                return (ListCreateResult){
                        .code = LIST_NULL_OPS,
                        .list = NULL
                };
        }
        if (!ops->copy) {
                return (ListCreateResult){
                        .code = LIST_NULL_COPY_OP,
                        .list = NULL
                };
        }
        if (!ops->equals) {
                return (ListCreateResult){
                        .code = LIST_NULL_EQUALS_OP,
                        .list = NULL
                };
        }

        SList* slist = calloc(1, sizeof(SList));
        if (!slist) {
                return (ListCreateResult){
                        .code = LIST_OBJECT_ALLOC_FAILED,
                        .list = NULL
                };
        }

        /* 保存回调表副本，使传入的 ops 不必与链表同寿命。 */
        ListTypeOps* ops_copy = calloc(1, sizeof(ListTypeOps));
        if (!ops_copy) {
                free(slist);
                return (ListCreateResult){
                        .code = LIST_OPS_ALLOC_FAILED,
                        .list = NULL
                };
        }

        *(ops_copy) = (ListTypeOps){
                .copy = ops->copy,
                .drop = ops->drop,
                .equals = ops->equals
        };

        slist->base.elem_size = elem_size;
        slist->base.size = 0;
        slist->base.vtbl = &SLIST_VTBL;
        slist->base.ops = ops_copy;

        slist->head = NULL;
        slist->tail = NULL;

        return (ListCreateResult){
                .code = LIST_OK,
                .list = &slist->base
        };
}

static ListElemResult slist_pop_front(List* self) {
        if (!self) {
                return (ListElemResult){
                        .code = LIST_NULL_LIST,
                        .elem = NULL
                };
        }

        SList* slist = container_of(self, SList, base);

        if (
                !slist->head ||
                !slist->tail
        ) {
                return (ListElemResult){
                        .code = LIST_EMPTY,
                        .elem = NULL
                };
        }

        SNode* first = slist->head;
        void* result = first->data;

        if (slist->head == slist->tail) {
                slist->head = NULL;
                slist->tail = NULL;
        } else {
                slist->head = slist->head->next;
        }

        /* 只释放节点，元素数据交给调用方。 */
        free(first);

        self->size--;

        return (ListElemResult){
                .code = LIST_OK,
                .elem = result
        };
}

static ListElemResult slist_pop_back(List* self) {
        if (!self) {
                return (ListElemResult){
                        .code = LIST_NULL_LIST,
                        .elem = NULL
                };
        }

        SList* slist = container_of(self, SList, base);

        if (
                !slist->head ||
                !slist->tail
        ) {
                return (ListElemResult){
                        .code = LIST_EMPTY,
                        .elem = NULL
                };
        }

        SNode* last = slist->tail;
        void* result = last->data;

        if (slist->head == slist->tail) {
                slist->head = NULL;
                slist->tail = NULL;
        } else {
                /* 单链表没有前驱指针，需要从头查找尾节点的前驱。 */
                SNode* prev = slist->head;

                while (prev->next != last) {
                        prev = prev->next;
                }

                prev->next = NULL;
                slist->tail = prev;
        }

        /* 只释放节点，元素数据交给调用方。 */
        free(last);

        self->size--;

        return (ListElemResult){
                .code = LIST_OK,
                .elem = result
        };
}

static ListErrorCode slist_push_front(List* self, const void* elem) {
        if (!self) {
                return LIST_NULL_LIST;
        }
        if (!elem) {
                return LIST_NULL_ELEM;
        }

        SList* slist = container_of(self, SList, base);

        SNode* new_node = calloc(1, sizeof(SNode));
        if (!new_node) {
                return LIST_NODE_ALLOC_FAILED;
        }

        void* result_copy = malloc(self->elem_size);
        if (!result_copy) {
                free(new_node);
                return LIST_ELEM_ALLOC_FAILED;
        }

        /* 复制失败时，copy 负责回收其已分配的内部资源。 */
        if (!self->ops->copy(result_copy, elem)) {
                free(result_copy);
                free(new_node);
                return LIST_ELEM_COPY_FAILED;
        }

        new_node->data = result_copy;
        new_node->next = slist->head;
        slist->head = new_node;

        if (!slist->tail) {
                slist->tail = new_node;
        }

        self->size++;

        return LIST_OK;
}

static ListErrorCode slist_push_back(List* self, const void* elem) {
        if (!self) {
                return LIST_NULL_LIST;
        }
        if (!elem) {
                return LIST_NULL_ELEM;
        }

        SList* slist = container_of(self, SList, base);

        SNode* new_node = calloc(1, sizeof(SNode));
        if (!new_node) {
                return LIST_NODE_ALLOC_FAILED;
        }

        void* result_copy = malloc(self->elem_size);
        if (!result_copy) {
                free(new_node);
                return LIST_ELEM_ALLOC_FAILED;
        }

        /* 复制失败时，copy 负责回收其已分配的内部资源。 */
        if (!self->ops->copy(result_copy, elem)) {
                free(result_copy);
                free(new_node);
                return LIST_ELEM_COPY_FAILED;
        }

        new_node->data = result_copy;
        new_node->next = NULL;

        if (slist->tail) {
                slist->tail->next = new_node;
        } else {
                slist->head = new_node;
        }

        slist->tail = new_node;

        self->size++;

        return LIST_OK;
}

static ListErrorCode slist_remove(List* self, const size_t index) {
        if (!self) {
                return LIST_NULL_LIST;
        }
        if (index >= self->size) {
                return LIST_INDEX_OUT_OF_RANGE;
        }

        SList* slist = container_of(self, SList, base);

        SNode* prev = NULL;
        SNode* current = slist->head;

        for (size_t i = 0; i < index; i++) {
                prev = current;
                current = current->next;
        }

        slist_node_free(slist, prev, current, current->next);

        return LIST_OK;
}

static ListErrorCode slist_destroy(List* self) {
        if (!self) {
                return LIST_NULL_LIST;
        }

        SList* slist = container_of(self, SList, base);

        SNode* current = NULL;

        while (self->size != 0) {
                current = slist->head;
                slist_node_free(
                        slist,
                        NULL,
                        current,
                        current->next
                );
        }

        /* 所有元素清理完成后再释放创建时保存的操作表副本。 */
        free((void*)slist->base.ops);

        free(slist);
        return LIST_OK;
}

static R_ListElemResult slist_get(const List* self, const size_t index) {
        if (!self) {
                return (R_ListElemResult){
                        .code = LIST_NULL_LIST,
                        .elem = NULL
                };
        }
        if (index >= self->size) {
                return (R_ListElemResult){
                        .code = LIST_INDEX_OUT_OF_RANGE,
                        .elem = NULL
                };
        }

        SNode* result = container_of(self, SList, base)->head;

        for (size_t i = 0; i < index; i++, result = result->next);

        return (R_ListElemResult){
                .code = LIST_OK,
                .elem = (const void*)result->data
        };
}

static ListIndexResult slist_index_of(const List* self, const void* target) {
        if (!self) {
                return (ListIndexResult){
                        .code = LIST_NULL_LIST,
                        .index = 0
                };
        }
        if (!target) {
                return (ListIndexResult){
                        .code = LIST_NULL_TARGET,
                        .index = 0
                };
        }

        SNode* result = container_of(self, SList, base)->head;

        size_t elem_nums = self->size;

        for (size_t i = 0; i < elem_nums; i++, result = result->next) {
                if (self->ops->equals(target, result->data)) {
                        return (ListIndexResult){
                                .code = LIST_OK,
                                .index = i
                        };
                }
        }

        return (ListIndexResult){
                .code = LIST_NOT_FOUND,
                .index = 0
        };
}
