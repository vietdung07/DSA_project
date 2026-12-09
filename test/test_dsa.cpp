#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "DSA/Structure/AvlTree.hpp"
#include "DSA/Structure/DoubleLinkedList.hpp"
#include "DSA/Structure/PriorityQueue.hpp"
#include "DSA/Structure/Queue.hpp"
#include "DSA/Structure/SingleLinkedList.hpp"
#include "DSA/Structure/Stack.hpp"
#include "DSA/Structure/Tree.hpp"

using namespace structure;

void TestSingleLinkedList()
{
    SingleLinkedList<int> sll;
    assert(sll.empty() && sll.isEmpty() && sll.size() == 0);

    std::ostringstream errBuf;
    auto *oldCerr = std::cerr.rdbuf(errBuf.rdbuf());
    sll.popFront();
    sll.popBack();
    sll.remove(0);
    sll.remove(-1);
    sll.insert(-1, 10);
    sll.insert(1, 10);
    sll.modify(0, 10);
    std::cerr.rdbuf(oldCerr);

    bool threw = false;
    try { (void)sll.front(); } catch (const std::out_of_range &) { threw = true; }
    assert(threw);
    threw = false;
    try { (void)sll.back(); } catch (const std::out_of_range &) { threw = true; }
    assert(threw);
    threw = false;
    try { (void)sll.at(0); } catch (const std::out_of_range &) { threw = true; }
    assert(threw);

    for (int i = 0; i < 50; ++i)
        sll.pushBack(i);
    assert(sll.size() == 50);
    assert(sll.front() == 0 && sll.back() == 49);
    sll.pushFront(-1);
    assert(sll.front() == -1 && sll.size() == 51);
    sll.modify(0, -100);
    assert(sll.at(0) == -100);
    assert(sll.search(25) == 26);
    assert(sll.search(999) == -1);

    SingleLinkedList<int> copy(sll);
    assert(copy.size() == sll.size());
    copy.remove(26);
    assert(copy.search(25) == -1);
    assert(sll.search(25) == 26);

    SingleLinkedList<int> moved(std::move(copy));
    assert(copy.empty() && moved.size() == 50);

    while (!sll.empty())
        sll.popBack();
    assert(sll.empty());
    std::cout << "[PASS] SingleLinkedList\n";
}

void TestDoubleLinkedList()
{
    DoubleLinkedList<int> dll;
    assert(dll.empty() && dll.size() == 0);

    std::ostringstream errBuf;
    auto *oldCerr = std::cerr.rdbuf(errBuf.rdbuf());
    dll.popFront();
    dll.popBack();
    dll.remove(0);
    dll.insert(5, 1);
    dll.modify(0, 1);
    std::cerr.rdbuf(oldCerr);

    dll.pushBack(10);
    dll.remove(0);
    assert(dll.empty());

    for (int i = 0; i < 100; ++i)
    {
        if (i % 2 == 0) dll.pushBack(i);
        else dll.pushFront(i);
    }
    assert(dll.size() == 100);

    DoubleLinkedList<int> assigned;
    assigned = dll;
    assert(assigned.size() == 100);
    for (std::size_t i = 0; i < dll.size(); ++i)
        assert(assigned.at(i) == dll.at(i));

    dll.remove(50);
    dll.popFront();
    dll.popBack();
    assert(dll.size() == 97);

    DoubleLinkedList<int> moved;
    moved = std::move(dll);
    assert(dll.empty() && moved.size() == 97);
    moved.clear();
    assert(moved.empty());
    std::cout << "[PASS] DoubleLinkedList\n";
}

void TestQueueAndStack()
{
    Queue<int> q;
    Stack<int> st;
    std::ostringstream errBuf;
    auto *oldCerr = std::cerr.rdbuf(errBuf.rdbuf());
    assert(q.front() == 0 && q.back() == 0);
    q.pop();
    assert(st.top() == 0);
    st.pop();
    std::cerr.rdbuf(oldCerr);

    for (int i = 1; i <= 100; ++i)
    {
        q.enqueue(i);
        st.push(i);
    }
    assert(q.size() == 100 && q.front() == 1 && q.back() == 100);
    assert(st.size() == 100 && st.top() == 100);

    Queue<int> qCopy(q);
    Stack<int> stCopy(st);
    for (int i = 1; i <= 100; ++i)
    {
        assert(qCopy.front() == i);
        qCopy.dequeue();
        assert(stCopy.top() == 101 - i);
        stCopy.pop();
    }
    assert(qCopy.empty() && stCopy.empty());
    std::cout << "[PASS] Queue & Stack\n";
}

void TestPriorityQueue()
{
    PriorityQueue<int> pq;
    std::ostringstream errBuf;
    auto *oldCerr = std::cerr.rdbuf(errBuf.rdbuf());
    pq.pop();
    assert(pq.top() == 0);
    std::cerr.rdbuf(oldCerr);

    std::vector<int> vals = {3, 1, 4, 1, 5, 9, 2, 6, 5};
    for (int v : vals) pq.push(v);
    std::sort(vals.rbegin(), vals.rend());
    for (int expected : vals)
    {
        assert(pq.top() == expected);
        pq.pop();
    }
    assert(pq.empty());
    std::cout << "[PASS] PriorityQueue\n";
}

void TestAvlTree()
{
    AvlTree<int> avl;
    std::set<int> ref;
    std::mt19937 rng(42);

    for (int i = 0; i < 500; ++i)
    {
        avl.insert(i);
        ref.insert(i);
    }
    assert(avl.size() == ref.size());

    avl.insert(100);
    assert(avl.size() == 500);

    for (int step = 0; step < 1000; ++step)
    {
        int key = static_cast<int>(rng() % 600);
        if (step % 3 == 0)
        {
            avl.insert(key);
            ref.insert(key);
        }
        else
        {
            avl.remove(key);
            ref.erase(key);
        }
        assert(avl.size() == ref.size());
    }

    std::vector<int> got;
    avl.inorder([&](const int &x) { got.push_back(x); });
    std::vector<int> expected(ref.begin(), ref.end());
    assert(got == expected);

    for (int k : expected)
    {
        assert(avl.contains(k));
        int *p = avl.find(k);
        assert(p && *p == k);
    }
    assert(!avl.contains(-1) && avl.find(-1) == nullptr);

    AvlTree<int> copy(avl);
    assert(copy.size() == avl.size());
    AvlTree<int> moved(std::move(copy));
    assert(copy.empty() && moved.size() == avl.size());

    for (int k : expected)
        avl.remove(k);
    assert(avl.empty() && avl.size() == 0);
    std::cout << "[PASS] AvlTree (1000+ randomized insert/delete/search/inorder)\n";
}

void TestTree()
{
    Tree<std::string> tree("root");
    auto *c1 = tree.addChild(tree.getRoot(), "child1");
    (void)tree.addChild(tree.getRoot(), "child2");
    auto *gc1 = tree.addChild(c1, "grandchild1");
    assert(tree.size() == 4);
    assert(tree.getHeight() == 3);
    assert(tree.depth(gc1) == 3);
    assert(tree.contains("grandchild1"));
    assert(tree.removeSubtree(c1));
    assert(tree.size() == 2);
    assert(!tree.contains("grandchild1"));
    assert(tree.contains("child2"));
    Tree<std::string> copy = tree;
    assert(copy.size() == 2);
    copy.clear();
    assert(copy.empty() && tree.size() == 2);
    std::cout << "[PASS] Tree\n";
}

int main()
{
    TestSingleLinkedList();
    TestDoubleLinkedList();
    TestQueueAndStack();
    TestPriorityQueue();
    TestAvlTree();
    TestTree();
    std::cout << "ALL DSA STRUCTURE TESTS PASSED.\n";
    return 0;
}
