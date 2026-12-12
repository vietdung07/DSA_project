#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iostream>
#include <utility>

namespace structure
{
    template <class T, class Compare = std::less<T>>
    class PriorityQueue
    {
    public:
        PriorityQueue() : root(nullptr), topNode(nullptr), nodeCount(0), comp() {}

        explicit PriorityQueue(const Compare &cmp)
            : root(nullptr), topNode(nullptr), nodeCount(0), comp(cmp)
        {
        }

        PriorityQueue(const PriorityQueue &other)
            : root(cloneNode(other.root)), topNode(nullptr), nodeCount(other.nodeCount), comp(other.comp)
        {
            topNode = findMin(root);
        }

        PriorityQueue(PriorityQueue &&other) noexcept
            : root(other.root), topNode(other.topNode), nodeCount(other.nodeCount), comp(std::move(other.comp))
        {
            other.root = nullptr;
            other.topNode = nullptr;
            other.nodeCount = 0;
        }

        PriorityQueue &operator=(const PriorityQueue &other)
        {
            if (this != &other)
            {
                Node *newRoot = cloneNode(other.root);
                destroyNode(root);
                root = newRoot;
                topNode = findMin(root);
                nodeCount = other.nodeCount;
                comp = other.comp;
            }
            return *this;
        }

        PriorityQueue &operator=(PriorityQueue &&other) noexcept
        {
            if (this != &other)
            {
                destroyNode(root);
                root = other.root;
                topNode = other.topNode;
                nodeCount = other.nodeCount;
                comp = std::move(other.comp);
                other.root = nullptr;
                other.topNode = nullptr;
                other.nodeCount = 0;
            }
            return *this;
        }

        ~PriorityQueue()
        {
            clear();
        }

        bool isEmpty() const
        {
            return nodeCount == 0;
        }

        bool empty() const
        {
            return nodeCount == 0;
        }

        std::size_t size() const
        {
            return nodeCount;
        }

        void clear()
        {
            destroyNode(root);
            root = nullptr;
            topNode = nullptr;
            nodeCount = 0;
        }

        void push(const T &value)
        {
            Node *inserted = nullptr;
            root = insertNode(root, value, inserted);
            ++nodeCount;
            if (!topNode || comp(topNode->data, inserted->data))
            {
                topNode = inserted;
            }
        }

        void push(T &&value)
        {
            Node *inserted = nullptr;
            root = insertNode(root, std::move(value), inserted);
            ++nodeCount;
            if (!topNode || comp(topNode->data, inserted->data))
            {
                topNode = inserted;
            }
        }

        void pop()
        {
            if (isEmpty())
            {
                std::cerr << "PriorityQueue is empty" << std::endl;
                return;
            }
            root = removeMin(root);
            --nodeCount;
            topNode = findMin(root);
        }

        T top() const
        {
            if (isEmpty())
            {
                std::cerr << "PriorityQueue is empty" << std::endl;
                return T();
            }
            return topNode->data;
        }

        void print() const
        {
            std::size_t index = 0;
            printInOrder(root, index);
        }

    private:
        struct Node
        {
            T data;
            int height;
            Node *left;
            Node *right;

            explicit Node(const T &value)
                : data(value), height(1), left(nullptr), right(nullptr)
            {
            }

            explicit Node(T &&value)
                : data(std::move(value)), height(1), left(nullptr), right(nullptr)
            {
            }
        };

        Node *root;
        Node *topNode;
        std::size_t nodeCount;
        Compare comp;

        static int nodeHeight(const Node *node) noexcept
        {
            return node ? node->height : 0;
        }

        static int balanceFactor(const Node *node) noexcept
        {
            return node ? (nodeHeight(node->left) - nodeHeight(node->right)) : 0;
        }

        static void updateHeight(Node *node) noexcept
        {
            if (node)
            {
                node->height = 1 + std::max(nodeHeight(node->left), nodeHeight(node->right));
            }
        }

        static Node *rotateLeft(Node *node) noexcept
        {
            Node *newRoot = node->right;
            node->right = newRoot->left;
            newRoot->left = node;
            updateHeight(node);
            updateHeight(newRoot);
            return newRoot;
        }

        static Node *rotateRight(Node *node) noexcept
        {
            Node *newRoot = node->left;
            node->left = newRoot->right;
            newRoot->right = node;
            updateHeight(node);
            updateHeight(newRoot);
            return newRoot;
        }

        static Node *rebalance(Node *node) noexcept
        {
            updateHeight(node);
            const int bf = balanceFactor(node);
            if (bf > 1)
            {
                if (balanceFactor(node->left) < 0)
                {
                    node->left = rotateLeft(node->left);
                }
                return rotateRight(node);
            }
            if (bf < -1)
            {
                if (balanceFactor(node->right) > 0)
                {
                    node->right = rotateRight(node->right);
                }
                return rotateLeft(node);
            }
            return node;
        }

        static Node *findMin(Node *node) noexcept
        {
            while (node && node->left)
            {
                node = node->left;
            }
            return node;
        }

        template <typename U>
        Node *insertNode(Node *node, U &&value, Node *&inserted)
        {
            if (!node)
            {
                inserted = new Node(std::forward<U>(value));
                return inserted;
            }
            if (comp(node->data, value))
            {
                node->left = insertNode(node->left, std::forward<U>(value), inserted);
            }
            else
            {
                node->right = insertNode(node->right, std::forward<U>(value), inserted);
            }
            return rebalance(node);
        }

        static Node *removeMin(Node *node) noexcept
        {
            if (!node->left)
            {
                Node *rightChild = node->right;
                delete node;
                return rightChild;
            }
            node->left = removeMin(node->left);
            return rebalance(node);
        }

        static void printInOrder(const Node *node, std::size_t &index)
        {
            if (!node)
            {
                return;
            }
            printInOrder(node->left, index);
            if (index > 0)
            {
                std::cout << " -> ";
            }
            std::cout << node->data;
            ++index;
            printInOrder(node->right, index);
        }

        static Node *cloneNode(const Node *node)
        {
            if (!node)
            {
                return nullptr;
            }
            Node *copy = new Node(node->data);
            copy->height = node->height;
            try
            {
                copy->left = cloneNode(node->left);
                copy->right = cloneNode(node->right);
            }
            catch (...)
            {
                destroyNode(copy);
                throw;
            }
            return copy;
        }

        static void destroyNode(Node *node) noexcept
        {
            if (!node)
            {
                return;
            }
            destroyNode(node->left);
            destroyNode(node->right);
            delete node;
        }
    };
}
