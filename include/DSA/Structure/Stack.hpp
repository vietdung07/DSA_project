#pragma once

#include <cstddef>
#include <iostream>
#include <utility>

namespace structure
{
    template <class T>
    class Stack
    {
    public:
        Stack() : head(nullptr), cap(0) {}

        Stack(const Stack &other) : head(nullptr), cap(0)
        {
            copyFrom(other);
        }

        Stack(Stack &&other) noexcept
            : head(other.head), cap(other.cap)
        {
            other.head = nullptr;
            other.cap = 0;
        }

        Stack &operator=(const Stack &other)
        {
            if (this != &other)
            {
                Stack temp(other);
                std::swap(head, temp.head);
                std::swap(cap, temp.cap);
            }
            return *this;
        }

        Stack &operator=(Stack &&other) noexcept
        {
            if (this != &other)
            {
                clear();
                head = other.head;
                cap = other.cap;
                other.head = nullptr;
                other.cap = 0;
            }
            return *this;
        }

        ~Stack()
        {
            clear();
        }

        bool isEmpty() const
        {
            return cap == 0;
        }

        bool empty() const
        {
            return cap == 0;
        }

        std::size_t size() const
        {
            return cap;
        }

        void clear()
        {
            while (head)
            {
                Node *temp = head;
                head = head->next;
                temp->next = nullptr;
                delete temp;
            }
            head = nullptr;
            cap = 0;
        }

        void push(const T &data)
        {
            head = new Node{data, head};
            ++cap;
        }

        void push(T &&data)
        {
            head = new Node{std::move(data), head};
            ++cap;
        }

        void pop()
        {
            if (isEmpty())
            {
                std::cerr << "Stack is empty" << std::endl;
                return;
            }
            Node *temp = head;
            head = head->next;
            temp->next = nullptr;
            delete temp;
            --cap;
        }

        T top() const
        {
            if (isEmpty())
            {
                std::cerr << "Stack is empty" << std::endl;
                return T();
            }
            return head->data;
        }

        void print() const
        {
            Node *cur = head;
            while (cur)
            {
                std::cout << cur->data;
                if (cur->next != nullptr)
                {
                    std::cout << " -> ";
                }
                cur = cur->next;
            }
        }

    private:
        struct Node
        {
            T data;
            Node *next;
        };

        void copyFrom(const Stack &other)
        {
            if (!other.head)
            {
                return;
            }
            head = new Node{other.head->data, nullptr};
            cap = 1;
            Node *tail = head;
            Node *cur = other.head->next;
            while (cur)
            {
                tail->next = new Node{cur->data, nullptr};
                tail = tail->next;
                ++cap;
                cur = cur->next;
            }
        }

        Node *head;
        std::size_t cap;
    };

    template <class T>
    using MyStack = Stack<T>;
}
