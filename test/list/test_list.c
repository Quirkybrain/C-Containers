#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "containers/list_type.h"

static int int_equals(const void* a, const void* b) {
        return *(const int*)a == *(const int*)b;
}

static int int_copy(void* dst, const void* src) {
        *(int*)dst = *(const int*)src;
        return 1;
}

LIST_TYPE(int, Int, int_equals, int_copy, NULL)

/* 按顺序检查所有元素，并确认紧随其后的索引越界。 */
static void assert_values(const List_Int* list, const int* values, size_t count) {
        for (size_t i = 0; i < count; i++) {
                List_Int_R_ElemResult got = List_Int_get(list, i);
                assert(got.code == LIST_OK && *got.elem == values[i]);
        }
        assert(List_Int_get(list, count).code == LIST_INDEX_OUT_OF_RANGE);
}

static void test_mixed_operations(ListKind kind) {
        List_IntCreateResult created = List_Int_new(kind);
        assert(created.code == LIST_OK);
        List_Int list = created.list;
        int a = 1, b = 2, c = 3, d = 4;

        /* 交替在两端插入并删除中间节点，检查每一步的顺序。 */
        assert(List_Int_push_front(&list, &b) == LIST_OK);
        assert_values(&list, (int[]){2}, 1);
        assert(List_Int_push_front(&list, &a) == LIST_OK);
        assert_values(&list, (int[]){1, 2}, 2);
        assert(List_Int_push_back(&list, &c) == LIST_OK);
        assert_values(&list, (int[]){1, 2, 3}, 3);
        assert(List_Int_remove(&list, 1) == LIST_OK);
        assert_values(&list, (int[]){1, 3}, 2);
        assert(List_Int_push_back(&list, &d) == LIST_OK);
        assert_values(&list, (int[]){1, 3, 4}, 3);

        /* 从两端弹出后继续插入，检查头尾连接仍然正确。 */
        List_IntElemResult popped = List_Int_pop_front(&list);
        assert(popped.code == LIST_OK && *popped.elem == 1);
        free(popped.elem);
        assert_values(&list, (int[]){3, 4}, 2);
        popped = List_Int_pop_back(&list);
        assert(popped.code == LIST_OK && *popped.elem == 4);
        free(popped.elem);
        assert_values(&list, (int[]){3}, 1);
        assert(List_Int_push_front(&list, &b) == LIST_OK);
        assert_values(&list, (int[]){2, 3}, 2);
        assert(List_Int_remove(&list, 1) == LIST_OK);
        assert_values(&list, (int[]){2}, 1);
        assert(List_Int_remove(&list, 0) == LIST_OK);
        assert_values(&list, NULL, 0);
        assert(List_Int_destroy(&list) == LIST_OK);
}

static void test_kind(ListKind kind) {
        /* 创建类型化链表；空链表的弹出、读取和删除应返回相应错误。 */
        List_IntCreateResult created = List_Int_new(kind);
        assert(created.code == LIST_OK && created.list.impl);
        List_Int list = created.list;
        assert(List_Int_pop_front(&list).code == LIST_EMPTY);
        assert(List_Int_pop_back(&list).code == LIST_EMPTY);
        assert(List_Int_get(&list, 0).code == LIST_INDEX_OUT_OF_RANGE);
        assert(List_Int_remove(&list, 0) == LIST_INDEX_OUT_OF_RANGE);
        assert(List_Int_push_back(&list, NULL) == LIST_NULL_ELEM);

        /* 两端插入形成 [1, 2, 3]；更改原变量后副本仍为 2。 */
        int one = 1, two = 2, three = 3, missing = 9;
        assert(List_Int_push_back(&list, &two) == LIST_OK);
        assert(List_Int_push_front(&list, &one) == LIST_OK);
        assert(List_Int_push_back(&list, &three) == LIST_OK);
        two = 20; /* push 插入的是副本。 */
        List_Int_R_ElemResult got = List_Int_get(&list, 1);
        assert(got.code == LIST_OK && *got.elem == 2);
        /* 查找已有、缺失和空目标，并检查越界读取。 */
        List_IntIndexResult found = List_Int_index_of(&list, &three);
        assert(found.code == LIST_OK && found.index == 2);
        assert(List_Int_index_of(&list, &missing).code == LIST_NOT_FOUND);
        assert(List_Int_index_of(&list, NULL).code == LIST_NULL_TARGET);
        assert(List_Int_get(&list, 3).code == LIST_INDEX_OUT_OF_RANGE);

        /* 删除中间节点，再从两端弹出并释放返回的元素。 */
        assert(List_Int_remove(&list, 1) == LIST_OK);
        List_IntElemResult popped = List_Int_pop_back(&list);
        assert(popped.code == LIST_OK && *popped.elem == 3);
        free(popped.elem);
        popped = List_Int_pop_front(&list);
        assert(popped.code == LIST_OK && *popped.elem == 1);
        free(popped.elem);
        assert(List_Int_get(&list, 0).code == LIST_INDEX_OUT_OF_RANGE);
        /* 清空后再次插入，验证头尾指针恢复。 */
        assert(List_Int_push_back(&list, &one) == LIST_OK);
        assert(List_Int_remove(&list, 0) == LIST_OK);
        /* 重复元素的查找返回首个索引；删除头尾后链表仍可使用。 */
        assert(List_Int_push_back(&list, &one) == LIST_OK);
        assert(List_Int_push_back(&list, &three) == LIST_OK);
        assert(List_Int_push_back(&list, &one) == LIST_OK);
        assert(List_Int_index_of(&list, &one).index == 0);
        assert(List_Int_remove(&list, 0) == LIST_OK); /* 删除头节点 */
        assert(*List_Int_get(&list, 0).elem == three);
        assert(List_Int_remove(&list, 1) == LIST_OK); /* 删除尾节点 */
        assert(List_Int_push_back(&list, &one) == LIST_OK);
        popped = List_Int_pop_front(&list); /* 多节点时弹出头节点 */
        assert(popped.code == LIST_OK && *popped.elem == three);
        free(popped.elem);
        popped = List_Int_pop_back(&list); /* 单节点时弹出尾节点 */
        assert(popped.code == LIST_OK && *popped.elem == one);
        free(popped.elem);
        /* 销毁非空链表会清空句柄；后续操作及空句柄返回错误。 */
        assert(List_Int_push_front(&list, &three) == LIST_OK);
        assert(List_Int_destroy(&list) == LIST_OK && !list.impl);
        assert(List_Int_destroy(&list) == LIST_NULL_LIST);
        assert(List_Int_push_front(NULL, &one) == LIST_NULL_LIST);
        assert(List_Int_push_back(&list, &one) == LIST_NULL_LIST);
        assert(List_Int_pop_front(&list).code == LIST_NULL_LIST);
        assert(List_Int_pop_back(&list).code == LIST_NULL_LIST);
        assert(List_Int_get(&list, 0).code == LIST_NULL_LIST);
        assert(List_Int_remove(&list, 0) == LIST_NULL_LIST);
        assert(List_Int_index_of(&list, &one).code == LIST_NULL_LIST);
}

int main(void) {
        /* 相同场景分别验证单向和双向实现。 */
        test_kind(SINGLY);
        test_kind(DOUBLY);
        test_kind(CIRCULAR_DOUBLY);
        test_mixed_operations(SINGLY);
        test_mixed_operations(DOUBLY);
        test_mixed_operations(CIRCULAR_DOUBLY);
        puts("test_list: OK");
        return 0;
}
