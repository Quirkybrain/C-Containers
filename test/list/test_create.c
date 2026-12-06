#include <assert.h>
#include <stdio.h>

#include "containers/list.h"

static int equals(const void* a, const void* b) { return *(const int*)a == *(const int*)b; }
static int copy(void* dst, const void* src) { *(int*)dst = *(const int*)src; return 1; }

int main(void) {
        ListTypeOps ops = { .equals = equals, .copy = copy, .drop = NULL };
        ListTypeOps no_copy = { .equals = equals };
        ListTypeOps no_equals = { .copy = copy };
        /* 创建时拒绝零大小的元素、空操作表及缺失的必需回调。 */
        assert(create_list(SINGLY, 0, &ops).code == LIST_INVALID_ELEM_SIZE);
        assert(create_list(SINGLY, sizeof(int), NULL).code == LIST_NULL_OPS);
        assert(create_list(SINGLY, sizeof(int), &no_copy).code == LIST_NULL_COPY_OP);
        assert(create_list(SINGLY, sizeof(int), &no_equals).code == LIST_NULL_EQUALS_OP);
        /* 单向和双向链表都能创建，且空链表可以销毁。 */
        for (ListKind kind = SINGLY; kind <= DOUBLY; kind++) {
                ListCreateResult created = create_list(kind, sizeof(int), &ops);
                assert(created.code == LIST_OK && created.list);
                assert(list_destroy(created.list) == LIST_OK);
        }
        /* 循环链表尚不支持，未定义的类型返回非法类型错误。 */
        assert(create_list(CIRCULAR, sizeof(int), &ops).code == LIST_UNSUPPORTED_TYPE);
        assert(create_list(CIRCULAR_DOUBLY, sizeof(int), &ops).code == LIST_UNSUPPORTED_TYPE);
        assert(create_list((ListKind)100, sizeof(int), &ops).code == LIST_INVALID_TYPE);
        puts("test_create: OK");
        return 0;
}
