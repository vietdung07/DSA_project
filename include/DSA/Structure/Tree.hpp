#pragma once

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <utility>

#include "Queue.hpp"

namespace structure
{
    template <class T>
    struct TreeNode
    {
        T data;
        TreeNode *leftmostChild;
        TreeNode *rightSibling;
    };

    template <class T>
    using MyTree = TreeNode<T>;

    template <class T>
    TreeNode<T> *createNode(const T &data)
    {
        return new TreeNode<T>{data, nullptr, nullptr};
    }

    template <class T>
    void addChild(TreeNode<T> *parent, TreeNode<T> *child)
    {
        if (parent == nullptr || child == nullptr)
        {
            return;
        }

        if (parent->leftmostChild == nullptr)
        {
            parent->leftmostChild = child;
            return;
        }

        TreeNode<T> *cur = parent->leftmostChild;
        while (cur->rightSibling != nullptr)
        {
            cur = cur->rightSibling;
        }
        cur->rightSibling = child;
    }

    template <class T>
    TreeNode<T> *addChild(TreeNode<T> *parent, const T &data)
    {
        if (parent == nullptr)
        {
            return nullptr;
        }
        TreeNode<T> *child = createNode(data);
        addChild(parent, child);
        return child;
    }

    template <class T>
    void clearTree(TreeNode<T> *&tree)
    {
        if (tree == nullptr)
        {
            return;
        }
        TreeNode<T> *child = tree->leftmostChild;
        while (child != nullptr)
        {
            TreeNode<T> *nextSibling = child->rightSibling;
            child->rightSibling = nullptr;
            clearTree(child);
            child = nextSibling;
        }
        tree->leftmostChild = nullptr;
        tree->rightSibling = nullptr;
        delete tree;
        tree = nullptr;
    }

    template <class T>
    bool removeSubtree(TreeNode<T> *parent, TreeNode<T> *target)
    {
        if (parent == nullptr || target == nullptr)
        {
            return false;
        }

        if (parent->leftmostChild == target)
        {
            parent->leftmostChild = target->rightSibling;
            target->rightSibling = nullptr;
            clearTree(target);
            return true;
        }

        TreeNode<T> *cur = parent->leftmostChild;
        while (cur != nullptr && cur->rightSibling != nullptr)
        {
            if (cur->rightSibling == target)
            {
                cur->rightSibling = target->rightSibling;
                target->rightSibling = nullptr;
                clearTree(target);
                return true;
            }
            cur = cur->rightSibling;
        }

        for (TreeNode<T> *t = parent->leftmostChild; t != nullptr; t = t->rightSibling)
        {
            if (removeSubtree(t, target))
            {
                return true;
            }
        }
        return false;
    }

    template <class T>
    TreeNode<T> *search(TreeNode<T> *tree, const T &value)
    {
        if (tree == nullptr)
        {
            return nullptr;
        }
        if (tree->data == value)
        {
            return tree;
        }
        for (TreeNode<T> *t = tree->leftmostChild; t != nullptr; t = t->rightSibling)
        {
            TreeNode<T> *found = search(t, value);
            if (found != nullptr)
            {
                return found;
            }
        }
        return nullptr;
    }

    template <class T>
    const TreeNode<T> *search(const TreeNode<T> *tree, const T &value)
    {
        if (tree == nullptr)
        {
            return nullptr;
        }
        if (tree->data == value)
        {
            return tree;
        }
        for (const TreeNode<T> *t = tree->leftmostChild; t != nullptr; t = t->rightSibling)
        {
            const TreeNode<T> *found = search(t, value);
            if (found != nullptr)
            {
                return found;
            }
        }
        return nullptr;
    }

    template <class T>
    std::size_t treeSize(const TreeNode<T> *tree)
    {
        if (tree == nullptr)
        {
            return 0;
        }
        std::size_t count = 1;
        for (const TreeNode<T> *t = tree->leftmostChild; t != nullptr; t = t->rightSibling)
        {
            count += treeSize(t);
        }
        return count;
    }

    template <class T>
    void preorder_traverse(const TreeNode<T> *tree)
    {
        if (tree == nullptr)
        {
            return;
        }
        std::cout << tree->data << ' ';
        for (const TreeNode<T> *t = tree->leftmostChild; t != nullptr; t = t->rightSibling)
        {
            preorder_traverse(t);
        }
    }

    template <class T>
    void postorder_traverse(const TreeNode<T> *tree)
    {
        if (tree == nullptr)
        {
            return;
        }
        for (const TreeNode<T> *t = tree->leftmostChild; t != nullptr; t = t->rightSibling)
        {
            postorder_traverse(t);
        }
        std::cout << tree->data << ' ';
    }

    template <class T>
    void inorder_traverse(const TreeNode<T> *tree)
    {
        if (tree == nullptr)
        {
            return;
        }
        inorder_traverse(tree->leftmostChild);
        std::cout << tree->data << ' ';
        if (tree->leftmostChild == nullptr)
        {
            return;
        }
        for (const TreeNode<T> *t = tree->leftmostChild->rightSibling; t != nullptr; t = t->rightSibling)
        {
            inorder_traverse(t);
        }
    }

    template <class T>
    void level_traverse(const TreeNode<T> *tree)
    {
        if (tree == nullptr)
        {
            return;
        }
        Queue<const TreeNode<T> *> q;
        q.enqueue(tree);
        while (!q.isEmpty())
        {
            const TreeNode<T> *node = q.front();
            q.dequeue();
            std::cout << node->data << ' ';
            for (const TreeNode<T> *t = node->leftmostChild; t != nullptr; t = t->rightSibling)
            {
                q.enqueue(t);
            }
        }
    }

    template <class T>
    int height(const TreeNode<T> *tree)
    {
        if (tree == nullptr)
        {
            return 0;
        }
        int res = 0;
        for (const TreeNode<T> *t = tree->leftmostChild; t != nullptr; t = t->rightSibling)
        {
            res = std::max(res, height(t));
        }
        return res + 1;
    }

    template <class T>
    int level(const TreeNode<T> *tree)
    {
        if (tree == nullptr)
        {
            return 0;
        }
        int res = 0;
        for (const TreeNode<T> *t = tree->leftmostChild; t != nullptr; t = t->rightSibling)
        {
            ++res;
        }
        return res;
    }

    template <class T>
    int depth(const TreeNode<T> *target, const TreeNode<T> *root)
    {
        if (root == nullptr || target == nullptr)
        {
            return 0;
        }
        if (root == target)
        {
            return 1;
        }
        for (const TreeNode<T> *t = root->leftmostChild; t != nullptr; t = t->rightSibling)
        {
            int d = depth(target, t);
            if (d > 0)
            {
                return d + 1;
            }
        }
        return 0;
    }

    template <class T>
    class Tree
    {
    public:
        using Node = TreeNode<T>;

        Tree() : root(nullptr) {}

        explicit Tree(const T &rootData) : root(createNode(rootData)) {}

        Tree(const Tree &other) : root(cloneNode(other.root)) {}

        Tree(Tree &&other) noexcept : root(other.root)
        {
            other.root = nullptr;
        }

        Tree &operator=(const Tree &other)
        {
            if (this != &other)
            {
                Tree temp(other);
                std::swap(root, temp.root);
            }
            return *this;
        }

        Tree &operator=(Tree &&other) noexcept
        {
            if (this != &other)
            {
                clear();
                root = other.root;
                other.root = nullptr;
            }
            return *this;
        }

        ~Tree()
        {
            clear();
        }

        bool empty() const
        {
            return root == nullptr;
        }

        bool isEmpty() const
        {
            return root == nullptr;
        }

        std::size_t size() const
        {
            return treeSize(root);
        }

        int getHeight() const
        {
            return height(root);
        }

        Node *getRoot()
        {
            return root;
        }

        const Node *getRoot() const
        {
            return root;
        }

        Node *setRoot(const T &data)
        {
            clear();
            root = createNode(data);
            return root;
        }

        Node *addChild(Node *parent, const T &data)
        {
            return structure::addChild(parent, data);
        }

        void addChild(Node *parent, Node *child)
        {
            structure::addChild(parent, child);
        }

        bool removeSubtree(Node *target)
        {
            if (root == nullptr || target == nullptr)
            {
                return false;
            }
            if (root == target)
            {
                clear();
                return true;
            }
            return structure::removeSubtree(root, target);
        }

        Node *search(const T &value)
        {
            return structure::search(root, value);
        }

        const Node *search(const T &value) const
        {
            return structure::search(root, value);
        }

        bool contains(const T &value) const
        {
            return structure::search(root, value) != nullptr;
        }

        int depth(const Node *target) const
        {
            return structure::depth(target, root);
        }

        void preorder() const
        {
            preorder_traverse(root);
        }

        void inorder() const
        {
            inorder_traverse(root);
        }

        void postorder() const
        {
            postorder_traverse(root);
        }

        void levelOrder() const
        {
            level_traverse(root);
        }

        void clear()
        {
            clearTree(root);
        }

    private:
        static Node *cloneNode(const Node *node)
        {
            if (node == nullptr)
            {
                return nullptr;
            }
            return new Node{node->data, cloneNode(node->leftmostChild), cloneNode(node->rightSibling)};
        }

        Node *root;
    };
}
