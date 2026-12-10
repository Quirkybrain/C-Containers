/**
 * @file cdlist.c
 * @author quirkybrain
 * @brief 循环双向链表操作
 * @version 0.1
 * @date 2026-12-09
 */

#include <stdlib.h>

#include "cdlist.h"
#include "list_internal.h"
#include "containers/container_of.h"
#include "containers/intrusive_list.h"

typedef struct CDNode {
        void* data;
        IntrusiveNode node;
} CDNode;

typedef struct CDList {
        List base;
        IntrusiveList head;
} CDList;

static const ListVtbl CDLIST_VTBL = {
        .get        = cdlist_get,
        .index_of   = cdlist_index_of,
        .push_front = cdlist_push_front,
        .push_back  = cdlist_push_back,
        .remove     = cdlist_remove,
        .pop_front  = cdlist_pop_front,
        .pop_back   = cdlist_pop_back,
        .destroy    = cdlist_destroy
};

ListCreateResult cdlist_create(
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

        CDList* cdlist = calloc(1, sizeof(CDList));
        if (!cdlist) {
                return (ListCreateResult){
                        .code = LIST_OBJECT_ALLOC_FAILED,
                        .list = NULL
                };
        }

        /* 保存回调表副本，使传入的 ops 不必与链表同寿命。 */
        ListTypeOps* ops_copy = calloc(1, sizeof(ListTypeOps));
        if (!ops_copy) {
                free(cdlist);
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

        cdlist->base.elem_size = elem_size;
        cdlist->base.size = 0;
        cdlist->base.vtbl = &CDLIST_VTBL;
        cdlist->base.ops = ops_copy;

        intrusive_node_init(&cdlist->head);

        return (ListCreateResult){
                .code = LIST_OK,
                .list = &cdlist->base
        };
}

static ListElemResult cdlist_pop_front(List* self) {
        if (!self) {
                return (ListElemResult){
                        .code = LIST_NULL_LIST,
                        .elem = NULL
                };
        }

        CDList* cdlist = container_of(self, CDList, base);

        IntrusiveNode* result_node = intrusive_list_pop_front(&cdlist->head);
        if (!result_node) {
                return (ListElemResult){
                        .code = LIST_EMPTY,
                        .elem = NULL
                };
        }

        CDNode* cdnode = i_list_entry(result_node, CDNode, node);
        void* result = cdnode->data;

        free(cdnode);

        self->size--;

        return (ListElemResult){
                .code = LIST_OK,
                .elem = result
        };
}

static ListElemResult cdlist_pop_back(List* self) {
        if(!self) {
                return (ListElemResult){
                        .code = LIST_NULL_LIST,
                        .elem = NULL
                };
        }

        CDList* cdlist = container_of(self, CDList, base);

        IntrusiveNode* result_node = intrusive_list_pop_back(&cdlist->head);
        if (!result_node) {
                return (ListElemResult){
                        .code = LIST_EMPTY,
                        .elem = NULL
                };
        }

        CDNode* cdnode = i_list_entry(result_node, CDNode, node);
        void* result = cdnode->data;

        free(cdnode);

        self->size--;

        return (ListElemResult){
                .code = LIST_OK,
                .elem = result
        };
}

static ListErrorCode cdlist_push_front(List* self, const void* elem) {
        if (!self) {
                return LIST_NULL_LIST;
        }
        if (!elem) {
                return LIST_NULL_ELEM;
        }

        CDList* cdlist = container_of(self, CDList, base);

        CDNode* new_cdnode = calloc(1, sizeof(CDNode));
        if (!new_cdnode) {
                return LIST_NODE_ALLOC_FAILED;
        }

        void* result_copy = malloc(self->elem_size);
        if (!result_copy) {
                free(new_cdnode);
                return LIST_ELEM_ALLOC_FAILED;
        }

        /* 复制失败时，copy 负责回收其已分配的内部资源。 */
        if (!self->ops->copy(result_copy, elem)) {
                free(result_copy);
                free(new_cdnode);
                return LIST_ELEM_COPY_FAILED;
        }

        new_cdnode->data = result_copy;

        intrusive_list_push_front(&new_cdnode->node, &cdlist->head);

        self->size++;

        return LIST_OK;
}

static ListErrorCode cdlist_push_back(List* self, const void* elem) {
        if (!self) {
                return LIST_NULL_LIST;
        }
        if (!elem) {
                return LIST_NULL_ELEM;
        }

        CDList* cdlist = container_of(self, CDList, base);

        CDNode* new_cdnode = calloc(1, sizeof(CDNode));
        if (!new_cdnode) {
                return LIST_NODE_ALLOC_FAILED;
        }

        void* result_copy = malloc(self->elem_size);
        if (!result_copy) {
                free(new_cdnode);
                return LIST_ELEM_ALLOC_FAILED;
        }

        /* 复制失败时，copy 负责回收其已分配的内部资源。 */
        if (!self->ops->copy(result_copy, elem)) {
                free(result_copy);
                free(new_cdnode);
                return LIST_ELEM_COPY_FAILED;
        }

        new_cdnode->data = result_copy;

        intrusive_list_push_back(&new_cdnode->node, &cdlist->head);

        self->size++;

        return LIST_OK;
}

static ListErrorCode cdlist_remove(List* self, const size_t index) {
        if (!self) {
                return LIST_NULL_LIST;
        }
        if (index >= self->size) {
                return LIST_INDEX_OUT_OF_RANGE;
        }

        IntrusiveList* node = container_of(self, CDList, base)->head.next;

        for (size_t i = 0; i < index; i++, node = node->next);

        CDNode* target_cdnode = i_list_entry(node, CDNode, node);
        intrusive_node_remove(node);

        if(self->ops->drop) {
                self->ops->drop(target_cdnode->data);
        }

        free(target_cdnode->data);
        free(target_cdnode);

        self->size--;

        return LIST_OK;
}

static ListErrorCode cdlist_destroy(List* self) {
        if (!self) {
                return LIST_NULL_LIST;
        }

        CDList* cdlist = container_of(self, CDList, base);
        
        IntrusiveNode* i_list_head = &cdlist->head;
        IntrusiveNode* pos;
        IntrusiveNode* tmp;

        i_list_for_each_safe(pos, tmp, i_list_head) {
                intrusive_node_remove(pos);
                CDNode* target_cdnode = i_list_entry(pos, CDNode, node);
                if (self->ops->drop) {
                        self->ops->drop(target_cdnode->data);
                }
                free(target_cdnode->data);
                free(target_cdnode);
        }

        /* 所有元素清理完成后再释放创建时保存的操作表副本。 */
        free((void*)cdlist->base.ops);

        free(cdlist);

        return LIST_OK;
}

static R_ListElemResult cdlist_get(const List* self, const size_t index) {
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

        IntrusiveNode* node = container_of(self, CDList, base)->head.next;
        for (size_t i = 0; i < index; i++, node = node->next);

        CDNode* result = i_list_entry(node, CDNode, node);
        return (R_ListElemResult){
                .code = LIST_OK,
                .elem = (const void*)result->data
        };
}

static ListIndexResult cdlist_index_of(const List* self, const void* target) {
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
        
        IntrusiveList* i_list_head = &container_of(self, CDList, base)->head;

        size_t index = 0;
        CDNode* current;
        i_list_for_each_entry(current, node, i_list_head) {
                if (self->ops->equals(target, current->data)) {
                        return (ListIndexResult){
                                .code = LIST_OK,
                                .index = index
                        };
                }
                index++;
        }

        return (ListIndexResult){
                .code = LIST_NOT_FOUND,
                .index = 0
        };
}