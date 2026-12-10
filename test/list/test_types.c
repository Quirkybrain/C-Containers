#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "containers/list_type.h"

static int int_equal(const void* a, const void* b) {
        return *(const int*)a == *(const int*)b;
}

static int int_copy(void* dst, const void* src) {
        *(int*)dst = *(const int*)src;
        return 1;
}

static int string_equal(const void* a, const void* b) {
        return strcmp(*(char* const*)a, *(char* const*)b) == 0;
}

static int string_copy(void* dst, const void* src) {
        /* 此类型的元素是 char*，只复制指针；字符串本身仍由调用方持有。 */
        *(char**)dst = *(char* const*)src;
        return 1;
}

LIST_TYPE(int, Int, int_equal, int_copy, NULL)
LIST_TYPE(char*, Str, string_equal, string_copy, NULL)

static void test_kind(ListKind kind) {
        /* 同时创建 int 和 char* 包装类型，验证它们可独立使用。 */
        List_IntCreateResult ints = List_Int_new(kind);
        List_StrCreateResult strings = List_Str_new(kind);
        assert(ints.code == LIST_OK && strings.code == LIST_OK);
        int n = 7;
        char text[] = "hello";
        char* str = text;
        assert(List_Int_push_back(&ints.list, &n) == LIST_OK);
        assert(List_Str_push_back(&strings.list, &str) == LIST_OK);
        /* char* 元素可读取、比较查找，并在 pop 后返回原指针值。 */
        List_Str_R_ElemResult got = List_Str_get(&strings.list, 0);
        assert(got.code == LIST_OK && strcmp(*got.elem, "hello") == 0);
        assert(List_Str_index_of(&strings.list, &str).code == LIST_OK);
        List_StrElemResult popped = List_Str_pop_front(&strings.list);
        assert(popped.code == LIST_OK && *popped.elem == text);
        free(popped.elem); /* 释放元素存储空间；text 是栈内存，不能 free。 */
        assert(List_Str_destroy(&strings.list) == LIST_OK);
        assert(List_Int_destroy(&ints.list) == LIST_OK);
}

int main(void) {
        /* 所有支持的链表实现都使用相同的类型化包装接口。 */
        test_kind(SINGLY);
        test_kind(DOUBLY);
        test_kind(CIRCULAR_DOUBLY);
        puts("test_types: OK");
        return 0;
}
