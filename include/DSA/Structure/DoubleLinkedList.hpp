#pragma once

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace structure
{
    template <class T>
    class DoubleLinkedList
    {
    public:
        DoubleLinkedList() : head(nullptr), tail(nullptr), cap(0) {}

        DoubleLinkedList(const DoubleLinkedList &other) : head(nullptr), tail(nullptr), cap(0)
        {
            copyFrom(other);
        }

        DoubleLinkedList(DoubleLinkedList &&other) noexcept
            : head(other.head), tail(other.tail), cap(other.cap)
        {
            other.head = nullptr;
            other.tail = nullptr;
            other.cap = 0;
        }

        DoubleLinkedList &operator=(const DoubleLinkedList &other)
        {
            if (this != &other)
            {
                DoubleLinkedList temp(other);
                std::swap(head, temp.head);
                std::swap(tail, temp.tail);
                std::swap(cap, temp.cap);
            }
            return *this;
        }

        DoubleLinkedList &operator=(DoubleLinkedList &&other) noexcept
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

        ~DoubleLinkedList()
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
                temp->prev = nullptr;
                delete temp;
            }
            head = nullptr;
            tail = nullptr;
            cap = 0;
        }

        void pushFront(const T &data)
        {
            insert(0, data);
        }

        void pushBack(const T &data)
        {
            insert(static_cast<int>(cap), data);
        }

        void popFront()
        {
            if (isEmpty())
            {
                std::cerr << "List is empty" << std::endl;
                return;
            }
            remove(0);
        }

        void popBack()
        {
            if (isEmpty())
            {
                std::cerr << "List is empty" << std::endl;
                return;
            }
            remove(static_cast<int>(cap - 1));
        }

        void insert(int index, const T &data)
        {
            if (index < 0 || static_cast<std::size_t>(index) > cap)
            {
                std::cerr << "Invalid index" << std::endl;
                return;
            }
            if (index == 0)
            {
                Node *temp = head;
                head = new Node{data, temp, nullptr};
                if (temp != nullptr)
                {
                    temp->prev = head;
                }
                else
                {
                    tail = head;
                }
                ++cap;
                return;
            }
            if (static_cast<std::size_t>(index) == cap)
            {
                Node *temp = tail;
                tail = new Node{data, nullptr, temp};
                if (temp != nullptr)
                {
                    temp->next = tail;
                }
                else
                {
                    head = tail;
                }
                ++cap;
                return;
            }
            Node *prevNode = nodeAt(static_cast<std::size_t>(index - 1));
            Node *nextNode = prevNode->next;
            Node *newNode = new Node{data, nextNode, prevNode};
            prevNode->next = newNode;
            nextNode->prev = newNode;
            ++cap;
        }

        void remove(int index)
        {
            if (index < 0 || static_cast<std::size_t>(index) >= cap)
            {
                std::cerr << "Invalid index" << std::endl;
                return;
            }
            if (index == 0)
            {
                Node *temp = head;
                head = head->next;
                temp->next = nullptr;
                temp->prev = nullptr;
                delete temp;
                --cap;
                if (head != nullptr)
                {
                    head->prev = nullptr;
                }
                else
                {
                    tail = nullptr;
                }
                return;
            }
            if (static_cast<std::size_t>(index) == cap - 1)
            {
                Node *temp = tail;
                tail = tail->prev;
                temp->next = nullptr;
                temp->prev = nullptr;
                delete temp;
                --cap;
                if (tail != nullptr)
                {
                    tail->next = nullptr;
                }
                else
                {
                    head = nullptr;
                }
                return;
            }
            Node *target = nodeAt(static_cast<std::size_t>(index));
            target->prev->next = target->next;
            target->next->prev = target->prev;
            target->next = nullptr;
            target->prev = nullptr;
            delete target;
            --cap;
        }

        template <typename Func>
        void traverse(Func func)
        {
            Node *cur = head;
            while (cur)
            {
                func(cur->data);
                cur = cur->next;
            }
        }

        template <typename Func>
        void traverse(Func func) const
        {
            const Node *cur = head;
            while (cur)
            {
                func(cur->data);
                cur = cur->next;
            }
        }

        void modify(int index, const T &data)
        {
            if (index < 0 || static_cast<std::size_t>(index) >= cap)
            {
                std::cerr << "Invalid index" << std::endl;
                return;
            }
            nodeAt(static_cast<std::size_t>(index))->data = data;
        }

        T &at(std::size_t index)
        {
            if (index >= cap)
            {
                throw std::out_of_range("DoubleLinkedList::at: index out of range");
            }
            return nodeAt(index)->data;
        }

        const T &at(std::size_t index) const
        {
            if (index >= cap)
            {
                throw std::out_of_range("DoubleLinkedList::at: index out of range");
            }
            return nodeAt(index)->data;
        }

        T &front()
        {
            if (isEmpty())
            {
                throw std::out_of_range("DoubleLinkedList::front: list is empty");
            }
            return head->data;
        }

        const T &front() const
        {
            if (isEmpty())
            {
                throw std::out_of_range("DoubleLinkedList::front: list is empty");
            }
            return head->data;
        }

        T &back()
        {
            if (isEmpty())
            {
                throw std::out_of_range("DoubleLinkedList::back: list is empty");
            }
            return tail->data;
        }

        const T &back() const
        {
            if (isEmpty())
            {
                throw std::out_of_range("DoubleLinkedList::back: list is empty");
            }
            return tail->data;
        }

        int search(const T &data) const
        {
            Node *cur = head;
            int i = 0;
            while (cur)
            {
                if (cur->data == data)
                {
                    return i;
                }
                ++i;
                cur = cur->next;
            }
            return -1;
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

        void printReverse() const
        {
            Node *cur = tail;
            while (cur)
            {
                std::cout << cur->data;
                if (cur->prev != nullptr)
                {
                    std::cout << " -> ";
                }
                cur = cur->prev;
            }
        }

    private:
        struct Node
        {
            T data;
            Node *next;
            Node *prev;
        };

        Node *nodeAt(std::size_t index) const
        {
            if (index < cap / 2)
            {
                Node *cur = head;
                for (std::size_t i = 0; i < index; ++i)
                {
                    cur = cur->next;
                }
                return cur;
            }
            Node *cur = tail;
            for (std::size_t i = cap - 1; i > index; --i)
            {
                cur = cur->prev;
            }
            return cur;
        }

        void copyFrom(const DoubleLinkedList &other)
        {
            Node *cur = other.head;
            while (cur)
            {
                pushBack(cur->data);
                cur = cur->next;
            }
        }

        Node *head;
        Node *tail;
        std::size_t cap;
    };

    template <class T>
    using DoubledLinkedList = DoubleLinkedList<T>;
}
