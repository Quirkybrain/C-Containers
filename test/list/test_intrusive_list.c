#include <assert.h>
#include <stddef.h>
#include <stdio.h>

#include "containers/intrusive_list_iterator.h"

typedef struct Item {
        int value;
        IntrusiveNode link;
} Item;

static void init_item(Item* item, int value) {
        item->value = value;
        intrusive_node_init(&item->link);
}

static void assert_detached(const IntrusiveNode* node) {
        assert(node->next == node && node->prev == node);
}

static void test_nodes(void) {
        IntrusiveList* head = intrusive_list_create();
        assert(head);
        assert(intrusive_list_pop_front(head) == NULL);
        assert(intrusive_list_pop_back(head) == NULL);

        Item a, b, c;
        init_item(&a, 1);
        init_item(&b, 2);
        init_item(&c, 3);
        intrusive_list_push_back(&b.link, head);
        intrusive_list_push_front(&a.link, head);
        intrusive_list_push_back(&c.link, head);

        const int expected[] = {1, 2, 3};
        size_t index = 0;
        IntrusiveNode* pos;
        i_list_for_each(pos, head) {
                assert(index < 3);
                assert(i_list_entry(pos, Item, link)->value == expected[index++]);
        }
        assert(index == 3);
        i_list_for_each_reverse(pos, head) {
                assert(index > 0);
                assert(i_list_entry(pos, Item, link)->value == expected[--index]);
        }
        assert(index == 0);

        intrusive_node_remove(&b.link);
        assert_detached(&b.link);
        intrusive_node_insert_before(&b.link, &c.link);
        assert(intrusive_list_pop_front(head) == &a.link);
        assert(intrusive_list_pop_back(head) == &c.link);
        assert(intrusive_list_pop_back(head) == &b.link);
        assert_detached(&a.link);
        assert_detached(&b.link);
        assert_detached(&c.link);
        assert(intrusive_list_pop_front(head) == NULL);

        /* 销毁非空链表只解除链接，不释放外层对象。 */
        intrusive_list_push_back(&a.link, head);
        intrusive_list_push_back(&b.link, head);
        intrusive_list_destroy(head);
        assert_detached(&a.link);
        assert_detached(&b.link);
        assert(a.value == 1 && b.value == 2);
}

static void test_safe_traversal(void) {
        IntrusiveList* head = intrusive_list_create();
        assert(head);
        Item items[3];
        for (int i = 0; i < 3; i++) {
                init_item(&items[i], i);
                intrusive_list_push_back(&items[i].link, head);
        }
        IntrusiveNode *pos, *tmp;
        int count = 0;
        i_list_for_each_safe(pos, tmp, head) {
                intrusive_node_remove(pos);
                count++;
        }
        assert(count == 3 && head->next == head && head->prev == head);
        for (int i = 0; i < 3; i++) {
                assert_detached(&items[i].link);
                intrusive_list_push_back(&items[i].link, head);
        }
        count = 0;
        i_list_for_each_safe_reverse(pos, tmp, head) {
                assert(i_list_entry(pos, Item, link)->value == 2 - count);
                intrusive_node_remove(pos);
                count++;
        }
        assert(count == 3 && head->next == head && head->prev == head);
        intrusive_list_destroy(head);
}

static void test_single_and_reuse(void) {
        IntrusiveList* head = intrusive_list_create();
        assert(head);
        intrusive_list_destroy(head);

        head = intrusive_list_create();
        assert(head);
        Item item;
        init_item(&item, 42);
        intrusive_list_push_front(&item.link, head);
        IntrusiveIter it = intrusive_iter_begin(head);
        assert(intrusive_iter_next(&it) == &item.link);
        assert(intrusive_iter_next(&it) == NULL);
        assert(intrusive_iter_prev(&it) == &item.link);
        assert(intrusive_iter_prev(&it) == NULL);
        assert(intrusive_list_pop_front(head) == &item.link);
        assert_detached(&item.link);
        assert(intrusive_list_pop_back(head) == NULL);

        intrusive_list_push_back(&item.link, head);
        it = intrusive_iter_end(head);
        assert(intrusive_iter_prev(&it) == &item.link);
        assert(intrusive_iter_remove(&it) == &item.link);
        assert_detached(&item.link);
        assert(intrusive_iter_next(&it) == NULL);

        intrusive_list_push_back(&item.link, head);
        assert(intrusive_list_pop_back(head) == &item.link);
        assert_detached(&item.link);
        assert(intrusive_list_pop_front(head) == NULL);
        intrusive_list_destroy(head);
}

static void test_iterator_remove_all(void) {
        IntrusiveList* head = intrusive_list_create();
        assert(head);
        Item items[3];
        for (int i = 0; i < 3; i++) {
                init_item(&items[i], i);
                intrusive_list_push_back(&items[i].link, head);
        }
        IntrusiveIter it = intrusive_iter_begin(head);
        for (int i = 0; i < 3; i++) {
                assert(intrusive_iter_next(&it) == &items[i].link);
                assert(intrusive_iter_remove(&it) == &items[i].link);
                assert_detached(&items[i].link);
        }
        assert(intrusive_iter_next(&it) == NULL);
        assert(intrusive_iter_remove(&it) == NULL);
        for (int i = 0; i < 3; i++) {
                intrusive_list_push_back(&items[i].link, head);
        }
        it = intrusive_iter_end(head);
        for (int i = 2; i >= 0; i--) {
                assert(intrusive_iter_prev(&it) == &items[i].link);
                if (i == 0) {
                        /* 边界失败不清除最近一次成功返回的节点。 */
                        assert(intrusive_iter_prev(&it) == NULL);
                }
                assert(intrusive_iter_remove(&it) == &items[i].link);
                assert_detached(&items[i].link);
        }
        assert(intrusive_iter_prev(&it) == NULL);
        assert(head->next == head && head->prev == head);
        intrusive_list_destroy(head);
}

static void test_iterator(void) {
        IntrusiveList* head = intrusive_list_create();
        assert(head);
        IntrusiveIter it = intrusive_iter_begin(head);
        assert(!intrusive_iter_has_next(&it) && !intrusive_iter_has_prev(&it));
        assert(intrusive_iter_next(&it) == NULL);
        assert(intrusive_iter_prev(&it) == NULL);
        assert(intrusive_iter_remove(&it) == NULL);

        Item a, b, c;
        init_item(&a, 1);
        init_item(&b, 2);
        init_item(&c, 3);
        intrusive_list_push_back(&a.link, head);
        intrusive_list_push_back(&b.link, head);
        intrusive_list_push_back(&c.link, head);
        it = intrusive_iter_begin(head);
        assert(intrusive_iter_next(&it) == &a.link);
        assert(intrusive_iter_next(&it) == &b.link);
        assert(intrusive_iter_prev(&it) == &b.link);
        assert(intrusive_iter_remove(&it) == &b.link);
        assert_detached(&b.link);
        assert(intrusive_iter_remove(&it) == NULL);
        assert(intrusive_iter_next(&it) == &c.link);
        assert(intrusive_iter_next(&it) == NULL);
        assert(intrusive_iter_remove(&it) == &c.link);
        assert_detached(&c.link);
        assert(intrusive_iter_prev(&it) == &a.link);
        assert(intrusive_iter_remove(&it) == &a.link);
        assert_detached(&a.link);
        assert(!intrusive_iter_has_next(&it) && !intrusive_iter_has_prev(&it));

        intrusive_list_push_back(&a.link, head);
        intrusive_list_push_back(&b.link, head);
        intrusive_list_push_back(&c.link, head);
        it = intrusive_iter_end(head);
        assert(intrusive_iter_remove(&it) == NULL);
        assert(intrusive_iter_prev(&it) == &c.link);
        assert(intrusive_iter_prev(&it) == &b.link);
        assert(intrusive_iter_prev(&it) == &a.link);
        assert(intrusive_iter_prev(&it) == NULL);
        intrusive_list_destroy(head);
        assert_detached(&a.link);
        assert_detached(&b.link);
        assert_detached(&c.link);
}

int main(void) {
        test_nodes();
        test_safe_traversal();
        test_single_and_reuse();
        test_iterator();
        test_iterator_remove_all();
        puts("test_intrusive_list: OK");
        return 0;
}
