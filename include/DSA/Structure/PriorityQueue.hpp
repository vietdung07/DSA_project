#pragma once

#include <cstddef>
#include <functional>
#include <iostream>
#include "SingleLinkedList.hpp"

namespace structure
{
    template <class T, class Compare = std::less<T>>
    class PriorityQueue
    {
    public:
        PriorityQueue() : heap(), comp() {}

        explicit PriorityQueue(const Compare &cmp) : heap(), comp(cmp) {}

        bool isEmpty() const
        {
            return heap.empty();
        }

        bool empty() const
        {
            return heap.empty();
        }

        std::size_t size() const
        {
            return heap.size();
        }

        void clear()
        {
            heap.clear();
        }

        void push(const T &value)
        {
            std::size_t index = 0;
            while (index < heap.size() && !comp(heap.at(index), value))
                ++index;
            heap.insert(static_cast<int>(index), value);
        }

        void push(T &&value)
        {
            push(static_cast<const T &>(value));
        }

        void pop()
        {
            if (isEmpty())
            {
                std::cerr << "PriorityQueue is empty" << std::endl;
                return;
            }
            heap.popFront();
        }

        T top() const
        {
            if (isEmpty())
            {
                std::cerr << "PriorityQueue is empty" << std::endl;
                return T();
            }
            return heap.front();
        }

        void print() const
        {
            std::size_t index = 0;
            heap.traverse([&index](const T &value)
            {
                if (index > 0)
                    std::cout << " -> ";
                std::cout << value;
                ++index;
            });
        }

    private:
        SingleLinkedList<T> heap;
        Compare comp;
    };
}
