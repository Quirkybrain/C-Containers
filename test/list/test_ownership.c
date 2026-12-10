#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "containers/list_type.h"

static int drops;
static int fail_copy;

typedef struct { char* text; } Item;

static int item_equals(const void* a, const void* b) {
        return strcmp(((const Item*)a)->text, ((const Item*)b)->text) == 0;
}

static int item_copy(void* dst, const void* src) {
        Item* out = dst;
        const Item* in = src;
        size_t length = strlen(in->text) + 1;
        out->text = malloc(length);
        if (!out->text) return 0;
        memcpy(out->text, in->text, length);
        if (fail_copy) {
                free(out->text); /* 失败时由 copy 回收内部资源。 */
                return 0;
        }
        return 1;
}

static void item_drop(void* value) {
        free(((Item*)value)->text);
        drops++;
}

LIST_TYPE(Item, Item, item_equals, item_copy, item_drop)

static void test_kind(ListKind kind) {
        /* 每种链表单独统计 drop 次数，避免上一次运行影响结果。 */
        drops = 0;
        fail_copy = 0;
        List_ItemCreateResult created = List_Item_new(kind);
        assert(created.code == LIST_OK);
        List_Item list = created.list;
        char text[] = "hello";
        Item item = { text };
        /* push 对字符串做深拷贝；修改原字符串不影响链表元素。 */
        assert(List_Item_push_back(&list, &item) == LIST_OK);
        text[0] = 'H';
        List_Item_R_ElemResult got = List_Item_get(&list, 0);
        assert(got.code == LIST_OK && strcmp(got.elem->text, "hello") == 0);
        /* 两端插入的 copy 失败后，原元素、长度和 drop 次数均不变。 */
        fail_copy = 1;
        assert(List_Item_push_front(&list, &item) == LIST_ELEM_COPY_FAILED);
        assert(List_Item_push_back(&list, &item) == LIST_ELEM_COPY_FAILED);
        assert(List_Item_get(&list, 1).code == LIST_INDEX_OUT_OF_RANGE && drops == 0);
        assert(strcmp(List_Item_get(&list, 0).elem->text, "hello") == 0);
        /* remove 调用 drop；pop 转移所有权，调用方自行 drop 和 free。 */
        fail_copy = 0;
        assert(List_Item_push_front(&list, &item) == LIST_OK);
        assert(List_Item_remove(&list, 0) == LIST_OK && drops == 1);
        List_ItemElemResult popped = List_Item_pop_back(&list);
        assert(popped.code == LIST_OK && drops == 1);
        item_drop(popped.elem);
        free(popped.elem);
        assert(drops == 2);
        /* destroy 对链表中剩余元素调用 drop。 */
        assert(List_Item_push_back(&list, &item) == LIST_OK);
        assert(List_Item_destroy(&list) == LIST_OK && drops == 3);

        /* pop_front 转移元素所有权，不调用 drop；调用方负责清理。 */
        created = List_Item_new(kind);
        assert(created.code == LIST_OK);
        list = created.list;
        assert(List_Item_push_front(&list, &item) == LIST_OK);
        popped = List_Item_pop_front(&list);
        assert(popped.code == LIST_OK && drops == 3);
        assert(strcmp(popped.elem->text, item.text) == 0);
        item_drop(popped.elem);
        free(popped.elem);
        assert(drops == 4);

        /* 销毁多元素链表时，每个剩余元素都恰好被清理一次。 */
        assert(List_Item_push_back(&list, &item) == LIST_OK);
        assert(List_Item_push_front(&list, &item) == LIST_OK);
        assert(List_Item_push_back(&list, &item) == LIST_OK);
        assert(List_Item_destroy(&list) == LIST_OK && drops == 7);
}

int main(void) {
        /* 所有支持的链表都遵循相同的元素所有权约定。 */
        test_kind(SINGLY);
        test_kind(DOUBLY);
        test_kind(CIRCULAR_DOUBLY);
        puts("test_ownership: OK");
        return 0;
}
