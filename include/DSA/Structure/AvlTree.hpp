#pragma once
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

        // Rotation
        Node *rotateLeft(Node *node);
        Node *rotateRight(Node *node);

        // Core operations
        Node *insert(Node *node, const T &value);
        Node *remove(Node *node, const T &value);
        Node *search(Node *node, const T &value) const;

        Node *findMin(Node *node) const;

        // Traversal
        void inorder(Node *node) const;
        void preorder(Node *node) const;
        void postorder(Node *node) const;

        // Memory management
        void clear(Node *node);

    public:
        AvlTree();
        ~AvlTree();

        bool empty() const;
        std::size_t size() const;

        void insert(const T &value);
        void remove(const T &value);

        bool contains(const T &value) const;

        void inorder() const;
        void preorder() const;
        void postorder() const;

        void clear();
    };
}