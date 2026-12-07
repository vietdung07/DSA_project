#pragma once

#include <cstddef>
#include <iostream>
#include <utility>

namespace structure
{
    template <class T>
    class Queue
    {
    public:
        Queue() : head(nullptr), tail(nullptr), cap(0) {}

        Queue(const Queue &other) : head(nullptr), tail(nullptr), cap(0)
        {
            copyFrom(other);
        }

        Queue(Queue &&other) noexcept
            : head(other.head), tail(other.tail), cap(other.cap)
        {
            other.head = nullptr;
            other.tail = nullptr;
            other.cap = 0;
        }

        Queue &operator=(const Queue &other)
        {
            if (this != &other)
            {
                Queue temp(other);
                std::swap(head, temp.head);
                std::swap(tail, temp.tail);
                std::swap(cap, temp.cap);
            }
            return *this;
        }

        Queue &operator=(Queue &&other) noexcept
        {
            if (this != &other)
            {
                clear();
                head = other.head;
                tail = other.tail;
                cap = other.cap;
                other.head = nullptr;
                other.tail = nullptr;
                other.cap = 0;
            }
            return *this;
        }

        ~Queue()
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
            tail = nullptr;
            cap = 0;
        }

        T front() const
        {
            if (isEmpty())
            {
                std::cerr << "Queue is empty" << std::endl;
                return T();
            }
            return head->data;
        }

        T back() const
        {
            if (isEmpty())
            {
                std::cerr << "Queue is empty" << std::endl;
                return T();
            }
            return tail->data;
        }

        void enqueue(const T &data)
        {
            appendNode(new Node{data, nullptr});
        }

        void enqueue(T &&data)
        {
            appendNode(new Node{std::move(data), nullptr});
        }

        void push(const T &data)
        {
            enqueue(data);
        }

        void push(T &&data)
        {
            enqueue(std::move(data));
        }

        void dequeue()
        {
            if (isEmpty())
            {
                std::cerr << "Queue is empty" << std::endl;
                return;
            }
            Node *temp = head;
            head = head->next;
            temp->next = nullptr;
            delete temp;
            if (!head)
            {
                tail = nullptr;
            }
            --cap;
        }

        void pop()
        {
            dequeue();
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

        void appendNode(Node *node)
        {
            if (tail)
            {
                tail->next = node;
                tail = node;
            }
            else
            {
                head = tail = node;
            }
            ++cap;
        }

        void copyFrom(const Queue &other)
        {
            Node *cur = other.head;
            while (cur)
            {
                enqueue(cur->data);
                cur = cur->next;
            }
        }

        Node *head;
        Node *tail;
        std::size_t cap;
    };

    template <class T>
    using MyQueue = Queue<T>;
}
