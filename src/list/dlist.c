/**
 * @file dlist.c
 * @author quirkybrain
 * @brief 双向链表操作
 * @version 0.1
 * @date 2026-12-02
 */

#include <stdlib.h>

#include "dlist.h"
#include "list_internal.h"
#include "containers/container_of.h"

/**
 * @brief 节点保存元素数据、下一个节点的位置以及上一个节点的位置
 */
typedef struct DNode {
        void*         data; /**< 元素数据 */
        struct DNode* next; /**< 下一个节点 */
        struct DNode* prev; /**< 上一个节点 */
} DNode;

/**
 * @brief 双向链表在通用接口之外保存头尾节点
 * @details 空链表的 head、tail 均为 NULL；非空时 tail->next、head->prev 均为 NULL。
 */
typedef struct DList {
        List   base; /**< 通用链表接口 */
        DNode* head; /**< 头节点 */
        DNode* tail; /**< 尾节点 */
} DList;

/**
 * @brief 双向链表操作接口实现
 */
static const ListVtbl DLIST_VTBL = {
        .get        = dlist_get,
        .index_of   = dlist_index_of,
        .push_front = dlist_push_front,
        .push_back  = dlist_push_back,
        .remove     = dlist_remove,
        .pop_front  = dlist_pop_front,
        .pop_back   = dlist_pop_back,
        .destroy    = dlist_destroy
};

/**
 * @brief 摘除并释放节点及其元素，更新头尾指针和元素数量
 * @param self 节点所属的双向链表
 * @param current 待删除的有效节点
 */
static inline void dlist_node_free(
        DList* self,
        DNode* current
) {
        /* 从链表摘除节点，同时维护头尾指针。 */
        if (current->prev) {
                current->prev->next = current->next;
        } else {
                self->head = current->next;
        }

        if (current->next) {
                current->next->prev = current->prev;
        } else {
                self->tail = current->prev;
        }

        /* 先清理元素内部资源，再释放元素存储和节点。 */
        if (self->base.ops && self->base.ops->drop) {
                self->base.ops->drop(current->data);
        }

        free(current->data);
        free(current);
        self->base.size--;
}

ListCreateResult dlist_create(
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

        DList* dlist = calloc(1, sizeof(DList));
        if (!dlist) {
                return (ListCreateResult){
                        .code = LIST_OBJECT_ALLOC_FAILED,
                        .list = NULL
                };
        }

        /* 保存回调表副本，使传入的 ops 不必与链表同寿命。 */
        ListTypeOps* ops_copy = calloc(1, sizeof(ListTypeOps));
        if (!ops_copy) {
                free(dlist);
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

        dlist->base.elem_size = elem_size;
        dlist->base.size = 0;
        dlist->base.vtbl = &DLIST_VTBL;
        dlist->base.ops = ops_copy;

        dlist->head = NULL;
        dlist->tail = NULL;

        return (ListCreateResult){
                .code = LIST_OK,
                .list = &dlist->base
        };
}
static ListElemResult dlist_pop_front (List* self) {
        if (!self) {
                return (ListElemResult){
                        .code = LIST_NULL_LIST,
                        .elem = NULL
                };
        }

        DList* dlist = container_of(self, DList, base);

        if (
                !dlist->head ||
                !dlist->tail
        ) {
                return (ListElemResult) {
                        .code = LIST_EMPTY,
                        .elem = NULL
                };
        }

        DNode* first = dlist->head;
        void* result = first->data;

        if (dlist->head == dlist->tail) {
                dlist->head = NULL;
                dlist->tail = NULL;
        } else {
                dlist->head = dlist->head->next;
                dlist->head->prev = NULL;
        }

        /* 只释放节点，元素数据交给调用方。 */
        free(first);

        self->size--;

        return (ListElemResult){
                .code = LIST_OK,
                .elem = result
        };
}

static ListElemResult dlist_pop_back (List* self) {
        if (!self) {
                return (ListElemResult){
                        .code = LIST_NULL_LIST,
                        .elem = NULL
                };
        }

        DList* dlist = container_of(self, DList, base);

        if (
                !dlist->head ||
                !dlist->tail
        ) {
                return (ListElemResult){
                        .code = LIST_EMPTY,
                        .elem = NULL
                };
        }

        DNode* last = dlist->tail;
        void* result = last->data;

        if (dlist->head == dlist->tail) {
                dlist->head = NULL;
                dlist->tail = NULL;
        } else {
                dlist->tail = dlist->tail->prev;
                dlist->tail->next = NULL;
        }

        free(last);

        self->size--;

        return (ListElemResult) {
                .code = LIST_OK,
                .elem = result
        };
}

static ListErrorCode dlist_push_front (List* self, const void* elem) {
        if (!self) {
                return LIST_NULL_LIST;
        }
        if (!elem) {
                return LIST_NULL_ELEM;
        }

        DList* dlist = container_of(self, DList, base);

        DNode* new_node = calloc(1, sizeof(DNode));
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


        if (!dlist->tail) {
                dlist->tail = new_node;
        } else {
                dlist->head->prev = new_node;
        }

        new_node->data = result_copy;
        new_node->next = dlist->head;
        new_node->prev = NULL;
        dlist->head = new_node;

        self->size++;

        return LIST_OK;
}

static ListErrorCode dlist_push_back (List* self, const void* elem) {
        if (!self) {
                return LIST_NULL_LIST;
        }
        if (!elem) {
                return LIST_NULL_ELEM;
        }

        DList* dlist = container_of(self, DList, base);

        DNode* new_node = calloc(1, sizeof(DNode));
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
        new_node->prev = dlist->tail;

        if (dlist->tail) {
                dlist->tail->next = new_node;
        } else {
                dlist->head = new_node;
        }

        dlist->tail = new_node;

        self->size++;

        return LIST_OK;
}

static ListErrorCode dlist_remove (List* self, const size_t index) {
        if (!self) {
                return LIST_NULL_LIST;
        }
        if (index >= self->size) {
                return LIST_INDEX_OUT_OF_RANGE;
        }

        DList* dlist = container_of(self, DList, base);

        DNode* current = dlist->head;

        for (size_t i = 0; i < index; i++, current = current->next);

        dlist_node_free(dlist, current);

        return LIST_OK;
}

static ListErrorCode dlist_destroy (List* self) {
        if (!self) {
                return LIST_NULL_LIST;
        }

        DList* dlist = container_of(self, DList, base);

        DNode* current = NULL;

        while (self->size != 0) {
                current = dlist->head;
                dlist_node_free(
                        dlist,
                        current
                );
        }

        /* 所有元素清理完成后再释放创建时保存的操作表副本。 */
        free((void*)dlist->base.ops);

        free(dlist);
        return LIST_OK;
}

static R_ListElemResult dlist_get (const List* self, const size_t index) {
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
        
        DNode* result = container_of(self, DList, base)->head;

        for (size_t i = 0; i < index; i++, result = result->next);

        return (R_ListElemResult){
                .code = LIST_OK,
                .elem = (const void*)result->data
        };
}
static ListIndexResult dlist_index_of (const List* self, const void* target) {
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

        DNode* result = container_of(self, DList, base)->head;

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
