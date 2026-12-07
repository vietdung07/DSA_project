#pragma once

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace structure
{
    template <class T>
    class SingleLinkedList
    {
    public:
        SingleLinkedList() : head(nullptr), cap(0) {}

        SingleLinkedList(const SingleLinkedList &other) : head(nullptr), cap(0)
        {
            copyFrom(other);
        }

        SingleLinkedList(SingleLinkedList &&other) noexcept
            : head(other.head), cap(other.cap)
        {
            other.head = nullptr;
            other.cap = 0;
        }

        SingleLinkedList &operator=(const SingleLinkedList &other)
        {
            if (this != &other)
            {
                SingleLinkedList temp(other);
                std::swap(head, temp.head);
                std::swap(cap, temp.cap);
            }
            return *this;
        }

        SingleLinkedList &operator=(SingleLinkedList &&other) noexcept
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

        ~SingleLinkedList()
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
                head = new Node{data, head};
                ++cap;
                return;
            }
            Node *prev = nodeAt(static_cast<std::size_t>(index - 1));
            prev->next = new Node{data, prev->next};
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
                delete temp;
                --cap;
                return;
            }
            Node *prev = nodeAt(static_cast<std::size_t>(index - 1));
            Node *temp = prev->next;
            prev->next = temp->next;
            temp->next = nullptr;
            delete temp;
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
                throw std::out_of_range("SingleLinkedList::at: index out of range");
            }
            return nodeAt(index)->data;
        }

        const T &at(std::size_t index) const
        {
            if (index >= cap)
            {
                throw std::out_of_range("SingleLinkedList::at: index out of range");
            }
            return nodeAt(index)->data;
        }

        T &front()
        {
            if (isEmpty())
            {
                throw std::out_of_range("SingleLinkedList::front: list is empty");
            }
            return head->data;
        }

        const T &front() const
        {
            if (isEmpty())
            {
                throw std::out_of_range("SingleLinkedList::front: list is empty");
            }
            return head->data;
        }

        T &back()
        {
            if (isEmpty())
            {
                throw std::out_of_range("SingleLinkedList::back: list is empty");
            }
            return nodeAt(cap - 1)->data;
        }

        const T &back() const
        {
            if (isEmpty())
            {
                throw std::out_of_range("SingleLinkedList::back: list is empty");
            }
            return nodeAt(cap - 1)->data;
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

    private:
        struct Node
        {
            T data;
            Node *next;
        };

        Node *nodeAt(std::size_t index) const
        {
            Node *cur = head;
            for (std::size_t i = 0; i < index; ++i)
            {
                cur = cur->next;
            }
            return cur;
        }

        void copyFrom(const SingleLinkedList &other)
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
}
