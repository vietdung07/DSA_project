#pragma once

#include <cstddef>
#include <functional>
#include <iostream>
#include <utility>
#include <vector>

namespace structure
{
    template <class T, class Container = std::vector<T>, class Compare = std::less<T>>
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
            heap.push_back(value);
            siftUp(heap.size() - 1);
        }

        void push(T &&value)
        {
            heap.push_back(std::move(value));
            siftUp(heap.size() - 1);
        }

        void pop()
        {
            if (isEmpty())
            {
                std::cerr << "PriorityQueue is empty" << std::endl;
                return;
            }
            heap[0] = std::move(heap.back());
            heap.pop_back();
            if (!heap.empty())
            {
                siftDown(0);
            }
        }

        T top() const
        {
            if (isEmpty())
            {
                std::cerr << "PriorityQueue is empty" << std::endl;
                return T();
            }
            return heap[0];
        }

        void print() const
        {
            for (std::size_t i = 0; i < heap.size(); ++i)
            {
                std::cout << heap[i];
                if (i + 1 < heap.size())
                {
                    std::cout << " -> ";
                }
            }
        }

    private:
        void siftUp(std::size_t index)
        {
            while (index > 0)
            {
                std::size_t parent = (index - 1) / 2;
                if (comp(heap[parent], heap[index]))
                {
                    std::swap(heap[parent], heap[index]);
                    index = parent;
                }
                else
                {
                    break;
                }
            }
        }

        void siftDown(std::size_t index)
        {
            std::size_t n = heap.size();
            while (true)
            {
                std::size_t best = index;
                std::size_t left = 2 * index + 1;
                std::size_t right = 2 * index + 2;

                if (left < n && comp(heap[best], heap[left]))
                {
                    best = left;
                }
                if (right < n && comp(heap[best], heap[right]))
                {
                    best = right;
                }

                if (best == index)
                {
                    break;
                }

                std::swap(heap[index], heap[best]);
                index = best;
            }
        }

        Container heap;
        Compare comp;
    };
}
