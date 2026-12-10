/**
 * @file list_internal.h
 * @author quirkybrain
 * @brief 表的内部结构隐藏
 * @version 0.1
 * @date 2026-12-01
 */

#ifndef LIST_INTERNAL_H_
#define LIST_INTERNAL_H_

#include "containers/list.h"

/**
 * @brief List 操作接口
 *
 * push 复制传入元素，原元素仍由调用方管理。
 * pop 移除元素并转移其数据所有权，调用方使用后须调用 drop（如有）并 free。
 * get 返回链表内部元素的只读借用指针，不能由调用方释放；元素被删除或
 * 链表被销毁后该指针失效。pop 移除该元素后，其数据由 pop 的调用方管理。
 * remove 和 destroy 清理并释放仍由链表持有的元素。
 * index_of 找到时返回 target 的 index。
 */
typedef struct ListVtbl {
        ListElemResult          (*pop_front)  (List* self); /**< 弹出首元素 */
        ListElemResult          (*pop_back)   (List* self); /**< 弹出尾元素 */
        ListErrorCode           (*destroy)    (List* self); /**< 销毁链表 */
        ListErrorCode           (*push_front) (List* self, const void* elem); /**< 在表头插入元素 */
        ListErrorCode           (*push_back)  (List* self, const void* elem); /**< 在表尾插入元素 */
        ListErrorCode           (*remove)     (List* self, const size_t index); /**< 删除指定位置的元素 */
        R_ListElemResult        (*get)        (const List* self, const size_t index); /**< 获取指定位置的元素 */
        ListIndexResult         (*index_of)   (const List* self, const void* target); /**< 查找元素位置 */
} ListVtbl;

/**
 * @brief List 实现的公共部分
 */
typedef struct List {
        size_t             elem_size; /**< 单个元素的字节数 */
        size_t             size;      /**< 当前元素个数 */
        const ListVtbl*    vtbl;      /**< 链表操作接口 */
        const ListTypeOps* ops;       /**< 元素类型操作表 */
} List;

/**
 * @brief 创建并初始化单链表
 * @param elem_size 元素的字节数，必须大于零
 * @param ops 元素操作表；copy 和 equals 必须非空，drop 可以为空
 * @return 成功时返回 LIST_OK 和链表指针；参数无效或分配失败时返回对应错误码及 NULL
 * @details 操作表会被复制；成功创建的链表由调用方负责销毁。
 */
ListCreateResult slist_create(size_t elem_size, const ListTypeOps* ops);

/**
 * @brief 创建并初始化双向链表
 * @param elem_size 元素的字节数，必须大于零
 * @param ops 元素操作表；copy 和 equals 必须非空，drop 可以为空
 * @return 成功时返回 LIST_OK 和链表指针；参数无效或分配失败时返回对应错误码及 NULL
 * @details 操作表会被复制；成功创建的链表由调用方负责销毁。
 */
ListCreateResult dlist_create(size_t elem_size, const ListTypeOps* ops);

ListCreateResult cdlist_create(size_t elem_size, const ListTypeOps* ops);
#endif
