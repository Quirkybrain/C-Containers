/**
 * @file dlist.h
 * @author quirkybrain
 * @brief 双向链表内部操作声明
 * @version 0.1
 * @date 2026-12-02
 */

#ifndef D_LIST_H_
#define D_LIST_H_


#include "containers/list.h"

/**
 * @brief 弹出首元素并转移其所有权
 * @param self 由双向链表创建的有效 List 指针
 * @return 成功时返回 LIST_OK 和元素指针；空链表返回 LIST_EMPTY，空指针返回 LIST_NULL_LIST
 * @details 调用方使用后须调用 drop（如有）并释放元素存储空间。
 */
static  ListElemResult          dlist_pop_front  (List* self);

/**
 * @brief 弹出尾元素并转移其所有权
 * @param self 由双向链表创建的有效 List 指针
 * @return 成功时返回 LIST_OK 和元素指针；空链表返回 LIST_EMPTY，空指针返回 LIST_NULL_LIST
 * @details 调用方须清理并释放返回的元素。
 */
static  ListElemResult          dlist_pop_back   (List* self);

/**
 * @brief 清理全部元素和节点，并释放链表及其操作表副本
 * @param self 由双向链表创建的有效 List 指针
 * @return 成功返回 LIST_OK；空指针返回 LIST_NULL_LIST
 * @details 销毁成功后 self 及其他指向该链表的指针均不可再使用。
 */
static  ListErrorCode           dlist_destroy    (List* self);

/**
 * @brief 将元素副本插入表头
 * @param self 由双向链表创建的有效 List 指针
 * @param elem 待复制的元素；原元素仍由调用方管理
 * @return 成功返回 LIST_OK；参数为空、分配失败或复制失败时返回对应错误码
 * @details 插入失败时链表内容和元素数量不变。
 */
static  ListErrorCode           dlist_push_front (List* self, const void* elem);

/**
 * @brief 将元素副本插入表尾
 * @param self 由双向链表创建的有效 List 指针
 * @param elem 待复制的元素；原元素仍由调用方管理
 * @return 成功返回 LIST_OK；参数为空、分配失败或复制失败时返回对应错误码
 * @details 插入失败时链表内容和元素数量不变。
 */
static  ListErrorCode           dlist_push_back  (List* self, const void* elem);

/**
 * @brief 删除指定位置的节点并清理其元素
 * @param self 由双向链表创建的有效 List 指针
 * @param index 从零开始的元素索引
 * @return 成功返回 LIST_OK；空指针返回 LIST_NULL_LIST，索引越界返回 LIST_INDEX_OUT_OF_RANGE
 */
static  ListErrorCode           dlist_remove     (List* self, const size_t index);

/**
 * @brief 获取指定位置元素的只读借用指针
 * @param self 由双向链表创建的有效 List 指针
 * @param index 从零开始的元素索引
 * @return 成功时返回 LIST_OK 和元素指针；空指针或索引越界时返回对应错误码及 NULL
 * @details 调用方不能释放借用指针；元素被删除或链表被销毁后指针失效。
 * 若元素被弹出，所有权转移给弹出操作的调用方。
 */
static  R_ListElemResult        dlist_get        (const List* self, const size_t index);

/**
 * @brief 查找首个与目标相等的元素
 * @param self 由双向链表创建的有效 List 指针
 * @param target 用于比较的目标元素
 * @return 找到时返回 LIST_OK 和索引；未找到返回 LIST_NOT_FOUND，参数为空返回对应错误码
 * @details 仅当状态码为 LIST_OK 时结果中的 index 有效。
 */
static  ListIndexResult         dlist_index_of   (const List* self, const void* target);

#endif
