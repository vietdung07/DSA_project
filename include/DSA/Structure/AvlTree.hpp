#pragma once

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <utility>

namespace structure
{
    template <typename T>
    class AvlTree
    {
    private:
        struct Node
        {
            T data;
            int height;
            Node *left;
            Node *right;

            Node(const T &value);
        };

        Node *root;
        std::size_t nodeCount;

        // Utility
        int getHeight(Node *node) const;
        int getBalanceFactor(Node *node) const;
        void updateHeight(Node *node);

        // Rotation & rebalance
        Node *rotateLeft(Node *node);
        Node *rotateRight(Node *node);
        Node *rebalance(Node *node);

        // Core operations
        Node *insert(Node *node, const T &value);
        Node *remove(Node *node, const T &value);
        Node *search(Node *node, const T &value) const;

        Node *findMin(Node *node) const;

        // Traversal
        void inorder(Node *node) const;
        void preorder(Node *node) const;
        void postorder(Node *node) const;

        template <typename Func>
        void inorder(const Node *node, Func &func) const;

        template <typename Func>
        void inorder(Node *node, Func &func);

        // Memory management
        Node *clone(const Node *node) const;
        void clear(Node *node);

    public:
        AvlTree();
        AvlTree(const AvlTree &other);
        AvlTree(AvlTree &&other) noexcept;
        AvlTree &operator=(const AvlTree &other);
        AvlTree &operator=(AvlTree &&other) noexcept;
        ~AvlTree();

        bool empty() const;
        std::size_t size() const;

        void insert(const T &value);
        void remove(const T &value);

        bool contains(const T &value) const;
        T *find(const T &value);
        const T *find(const T &value) const;

        void inorder() const;
        void preorder() const;
        void postorder() const;

        template <typename Func>
        void inorder(Func func);

        template <typename Func>
        void inorder(Func func) const;

        void clear();
    };

    // ============================================================
    //                  IMPLEMENTATION
    // ============================================================

    template <typename T>
    AvlTree<T>::Node::Node(const T &value)
        : data(value), height(1), left(nullptr), right(nullptr)
    {
    }

    template <typename T>
    int AvlTree<T>::getHeight(Node *node) const
    {
        return node ? node->height : 0;
    }

    template <typename T>
    int AvlTree<T>::getBalanceFactor(Node *node) const
    {
        return node ? getHeight(node->left) - getHeight(node->right) : 0;
    }

    template <typename T>
    void AvlTree<T>::updateHeight(Node *node)
    {
        if (node)
        {
            node->height = 1 + std::max(getHeight(node->left), getHeight(node->right));
        }
    }

    template <typename T>
    typename AvlTree<T>::Node *AvlTree<T>::rotateLeft(Node *node)
    {
        if (!node || !node->right)
        {
            return node;
        }
        Node *newRoot = node->right;
        node->right = newRoot->left;
        newRoot->left = node;
        updateHeight(node);
        updateHeight(newRoot);
        return newRoot;
    }

    template <typename T>
    typename AvlTree<T>::Node *AvlTree<T>::rotateRight(Node *node)
    {
        if (!node || !node->left)
        {
            return node;
        }
        Node *newRoot = node->left;
        node->left = newRoot->right;
        newRoot->right = node;
        updateHeight(node);
        updateHeight(newRoot);
        return newRoot;
    }

    template <typename T>
    typename AvlTree<T>::Node *AvlTree<T>::rebalance(Node *node)
    {
        if (!node)
        {
            return nullptr;
        }
        updateHeight(node);
        int balance = getBalanceFactor(node);

        if (balance > 1)
        {
            if (getBalanceFactor(node->left) < 0)
            {
                node->left = rotateLeft(node->left);
            }
            return rotateRight(node);
        }

        if (balance < -1)
        {
            if (getBalanceFactor(node->right) > 0)
            {
                node->right = rotateRight(node->right);
            }
            return rotateLeft(node);
        }

        return node;
    }

    template <typename T>
    typename AvlTree<T>::Node *AvlTree<T>::insert(Node *node, const T &value)
    {
        if (!node)
        {
            ++nodeCount;
            return new Node(value);
        }

        if (value < node->data)
        {
            node->left = insert(node->left, value);
        }
        else if (node->data < value)
        {
            node->right = insert(node->right, value);
        }
        else
        {
            return node;
        }

        return rebalance(node);
    }

    template <typename T>
    typename AvlTree<T>::Node *AvlTree<T>::findMin(Node *node) const
    {
        if (!node)
        {
            return nullptr;
        }
        while (node->left)
        {
            node = node->left;
        }
        return node;
    }

    template <typename T>
    typename AvlTree<T>::Node *AvlTree<T>::remove(Node *node, const T &value)
    {
        if (!node)
        {
            return nullptr;
        }

        if (value < node->data)
        {
            node->left = remove(node->left, value);
        }
        else if (node->data < value)
        {
            node->right = remove(node->right, value);
        }
        else
        {
            if (!node->left || !node->right)
            {
                Node *child = node->left ? node->left : node->right;
                delete node;
                --nodeCount;
                return child;
            }

            Node *successor = findMin(node->right);
            node->data = successor->data;
            node->right = remove(node->right, successor->data);
        }

        return rebalance(node);
    }

    template <typename T>
    typename AvlTree<T>::Node *AvlTree<T>::search(Node *node, const T &value) const
    {
        while (node)
        {
            if (value < node->data)
            {
                node = node->left;
            }
            else if (node->data < value)
            {
                node = node->right;
            }
            else
            {
                return node;
            }
        }
        return nullptr;
    }

    template <typename T>
    void AvlTree<T>::inorder(Node *node) const
    {
        if (!node)
        {
            return;
        }
        inorder(node->left);
        std::cout << node->data << ' ';
        inorder(node->right);
    }

    template <typename T>
    void AvlTree<T>::preorder(Node *node) const
    {
        if (!node)
        {
            return;
        }
        std::cout << node->data << ' ';
        preorder(node->left);
        preorder(node->right);
    }

    template <typename T>
    void AvlTree<T>::postorder(Node *node) const
    {
        if (!node)
        {
            return;
        }
        postorder(node->left);
        postorder(node->right);
        std::cout << node->data << ' ';
    }

    template <typename T>
    template <typename Func>
    void AvlTree<T>::inorder(const Node *node, Func &func) const
    {
        if (!node)
        {
            return;
        }
        inorder(node->left, func);
        func(node->data);
        inorder(node->right, func);
    }

    template <typename T>
    template <typename Func>
    void AvlTree<T>::inorder(Node *node, Func &func)
    {
        if (!node)
        {
            return;
        }
        inorder(node->left, func);
        func(node->data);
        inorder(node->right, func);
    }

    template <typename T>
    typename AvlTree<T>::Node *AvlTree<T>::clone(const Node *node) const
    {
        if (!node)
        {
            return nullptr;
        }
        Node *copy = new Node(node->data);
        copy->height = node->height;
        copy->left = clone(node->left);
        copy->right = clone(node->right);
        return copy;
    }

    template <typename T>
    void AvlTree<T>::clear(Node *node)
    {
        if (!node)
        {
            return;
        }
        clear(node->left);
        clear(node->right);
        delete node;
    }

    template <typename T>
    AvlTree<T>::AvlTree() : root(nullptr), nodeCount(0)
    {
    }

    template <typename T>
    AvlTree<T>::AvlTree(const AvlTree &other)
        : root(clone(other.root)), nodeCount(other.nodeCount)
    {
    }

    template <typename T>
    AvlTree<T>::AvlTree(AvlTree &&other) noexcept
        : root(other.root), nodeCount(other.nodeCount)
    {
        other.root = nullptr;
        other.nodeCount = 0;
    }

    template <typename T>
    AvlTree<T> &AvlTree<T>::operator=(const AvlTree &other)
    {
        if (this != &other)
        {
            Node *newRoot = clone(other.root);
            clear(root);
            root = newRoot;
            nodeCount = other.nodeCount;
        }
        return *this;
    }

    template <typename T>
    AvlTree<T> &AvlTree<T>::operator=(AvlTree &&other) noexcept
    {
        if (this != &other)
        {
            clear(root);
            root = other.root;
            nodeCount = other.nodeCount;
            other.root = nullptr;
            other.nodeCount = 0;
        }
        return *this;
    }

    template <typename T>
    AvlTree<T>::~AvlTree()
    {
        clear();
    }

    template <typename T>
    bool AvlTree<T>::empty() const
    {
        return nodeCount == 0;
    }

    template <typename T>
    std::size_t AvlTree<T>::size() const
    {
        return nodeCount;
    }

    template <typename T>
    void AvlTree<T>::insert(const T &value)
    {
        root = insert(root, value);
    }

    template <typename T>
    void AvlTree<T>::remove(const T &value)
    {
        root = remove(root, value);
    }

    template <typename T>
    bool AvlTree<T>::contains(const T &value) const
    {
        return search(root, value) != nullptr;
    }

    template <typename T>
    T *AvlTree<T>::find(const T &value)
    {
        Node *found = search(root, value);
        return found ? &found->data : nullptr;
    }

    template <typename T>
    const T *AvlTree<T>::find(const T &value) const
    {
        Node *found = search(root, value);
        return found ? &found->data : nullptr;
    }

    template <typename T>
    void AvlTree<T>::inorder() const
    {
        inorder(root);
    }

    template <typename T>
    void AvlTree<T>::preorder() const
    {
        preorder(root);
    }

    template <typename T>
    void AvlTree<T>::postorder() const
    {
        postorder(root);
    }

    template <typename T>
    template <typename Func>
    void AvlTree<T>::inorder(Func func)
    {
        inorder(root, func);
    }

    template <typename T>
    template <typename Func>
    void AvlTree<T>::inorder(Func func) const
    {
        inorder(root, func);
    }

    template <typename T>
    void AvlTree<T>::clear()
    {
        clear(root);
        root = nullptr;
        nodeCount = 0;
    }
}
