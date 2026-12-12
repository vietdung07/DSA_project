#include <algorithm>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <queue>
#include <random>
#include <set>
#include <vector>

#include "DSA/Structure/AvlTree.hpp"
#include "DSA/Structure/PriorityQueue.hpp"
#include "DSA/Structure/SingleLinkedList.hpp"

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

namespace
{
    volatile std::size_t g_sink = 0;

    template <typename T>
    inline void DoNotOptimize(const T &v)
    {
        g_sink ^= static_cast<std::size_t>(v);
    }

    template <typename Setup, typename Work>
    double MedianMs(int trials, Setup setup, Work work)
    {
        std::vector<double> samples;
        samples.reserve(static_cast<std::size_t>(trials));
        for (int t = 0; t < trials; ++t)
        {
            setup();
            auto t0 = Clock::now();
            work();
            auto t1 = Clock::now();
            samples.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        }
        std::sort(samples.begin(), samples.end());
        return samples[samples.size() / 2];
    }

    void BenchAvlVsSet(const fs::path &outDir)
    {
        std::ofstream csv(outDir / "bench_avl.csv", std::ios::trunc);
        csv << "n,avl_insert_ms,set_insert_ms,avl_search_ms,set_search_ms,avl_remove_ms,set_remove_ms,avl_inorder_ms\n";
        csv << std::fixed << std::setprecision(4);

        const std::vector<std::size_t> sizes = {1000, 10000, 50000, 100000};
        const int trials = 5;

        for (std::size_t n : sizes)
        {
            std::vector<int> keys(n);
            std::iota(keys.begin(), keys.end(), 1);
            std::mt19937 rng(20261213 + static_cast<unsigned>(n));
            std::shuffle(keys.begin(), keys.end(), rng);
            std::vector<int> queries(10000);
            for (std::size_t i = 0; i < queries.size(); ++i)
                queries[i] = static_cast<int>((rng() % (n * 2)) + 1);

            structure::AvlTree<int> avl;
            double avlIns = MedianMs(trials, [&]() { avl.clear(); }, [&]()
            {
                for (int k : keys) avl.insert(k);
            });

            std::set<int> st;
            double setIns = MedianMs(trials, [&]() { st.clear(); }, [&]()
            {
                for (int k : keys) st.insert(k);
            });

            double avlSearch = MedianMs(trials, []() {}, [&]()
            {
                std::size_t hits = 0;
                for (int q : queries) hits += avl.contains(q) ? 1 : 0;
                DoNotOptimize(hits);
            });

            double setSearch = MedianMs(trials, []() {}, [&]()
            {
                std::size_t hits = 0;
                for (int q : queries) hits += st.count(q);
                DoNotOptimize(hits);
            });

            double avlInorder = MedianMs(trials, []() {}, [&]()
            {
                std::size_t acc = 0;
                avl.inorder([&](const int &v) { acc += static_cast<std::size_t>(v); });
                DoNotOptimize(acc);
            });

            std::vector<int> remKeys(keys.begin(), keys.begin() + static_cast<std::ptrdiff_t>(std::min<std::size_t>(n, 10000)));
            double avlRem = MedianMs(trials, [&]()
            {
                avl.clear();
                for (int k : keys) avl.insert(k);
            }, [&]()
            {
                for (int k : remKeys) avl.remove(k);
            });

            double setRem = MedianMs(trials, [&]()
            {
                st.clear();
                for (int k : keys) st.insert(k);
            }, [&]()
            {
                for (int k : remKeys) st.erase(k);
            });

            csv << n << ',' << avlIns << ',' << setIns << ',' << avlSearch << ',' << setSearch
                << ',' << avlRem << ',' << setRem << ',' << avlInorder << '\n';
            std::cout << "[AVL] n=" << n << " ins=" << avlIns << "/" << setIns
                      << " ms, search(10k)=" << avlSearch << "/" << setSearch
                      << " ms, rem(10k)=" << avlRem << "/" << setRem
                      << " ms, inorder=" << avlInorder << " ms\n";
        }
    }

    void BenchPriorityQueueVsStd(const fs::path &outDir)
    {
        std::ofstream csv(outDir / "bench_pq.csv", std::ios::trunc);
        csv << "n,custom_push_ms,std_push_ms,custom_pop_ms,std_pop_ms\n";
        csv << std::fixed << std::setprecision(4);

        const std::vector<std::size_t> sizes = {1000, 10000, 50000, 100000};
        const int trials = 5;

        for (std::size_t n : sizes)
        {
            std::vector<int> keys(n);
            std::iota(keys.begin(), keys.end(), 1);
            std::mt19937 rng(4242 + static_cast<unsigned>(n));
            std::shuffle(keys.begin(), keys.end(), rng);

            structure::PriorityQueue<int> pq;
            double customPush = MedianMs(trials, [&]() { pq.clear(); }, [&]()
            {
                for (int k : keys) pq.push(k);
            });

            double customPop = MedianMs(trials, [&]()
            {
                pq.clear();
                for (int k : keys) pq.push(k);
            }, [&]()
            {
                std::size_t acc = 0;
                while (!pq.empty()) { acc += static_cast<std::size_t>(pq.top()); pq.pop(); }
                DoNotOptimize(acc);
            });

            std::priority_queue<int> spq;
            double stdPush = MedianMs(trials, [&]() { spq = std::priority_queue<int>(); }, [&]()
            {
                for (int k : keys) spq.push(k);
            });

            double stdPop = MedianMs(trials, [&]()
            {
                spq = std::priority_queue<int>();
                for (int k : keys) spq.push(k);
            }, [&]()
            {
                std::size_t acc = 0;
                while (!spq.empty()) { acc += static_cast<std::size_t>(spq.top()); spq.pop(); }
                DoNotOptimize(acc);
            });

            csv << n << ',' << customPush << ',' << stdPush << ',' << customPop << ',' << stdPop << '\n';
            std::cout << "[PQ]  n=" << n << " push=" << customPush << "/" << stdPush
                      << " ms, pop=" << customPop << "/" << stdPop << " ms\n";
        }
    }

    void BenchLists(const fs::path &outDir)
    {
        std::ofstream csv(outDir / "bench_lists.csv", std::ios::trunc);
        csv << "n,sll_push_front_ms,sll_push_back_ms,sll_traverse_ms,sll_search_1k_ms\n";
        csv << std::fixed << std::setprecision(4);

        const std::vector<std::size_t> sizes = {1000, 5000, 10000, 20000};
        const int trials = 3;

        for (std::size_t n : sizes)
        {
            structure::SingleLinkedList<int> sll;
            double sllFront = MedianMs(trials, [&]() { sll.clear(); }, [&]()
            {
                for (std::size_t i = 0; i < n; ++i) sll.pushFront(static_cast<int>(i));
            });

            double sllBack = MedianMs(trials, [&]() { sll.clear(); }, [&]()
            {
                for (std::size_t i = 0; i < n; ++i) sll.pushBack(static_cast<int>(i));
            });

            double sllTrav = MedianMs(5, []() {}, [&]()
            {
                std::size_t acc = 0;
                sll.traverse([&](const int &v) { acc += static_cast<std::size_t>(v); });
                DoNotOptimize(acc);
            });

            std::mt19937 rng(777 + static_cast<unsigned>(n));
            std::vector<int> queries(1000);
            for (std::size_t i = 0; i < queries.size(); ++i)
                queries[i] = static_cast<int>(rng() % (n * 2));

            double sllSearch = MedianMs(3, []() {}, [&]()
            {
                std::size_t hits = 0;
                for (int q : queries) hits += (sll.search(q) >= 0) ? 1 : 0;
                DoNotOptimize(hits);
            });

            csv << n << ',' << sllFront << ',' << sllBack << ',' << sllTrav << ',' << sllSearch << '\n';
            std::cout << "[SLL] n=" << n << " front=" << sllFront << " ms, back=" << sllBack
                      << " ms, trav=" << sllTrav << " ms, search(1k)=" << sllSearch << " ms\n";
        }
    }
}

int main()
{
    fs::path outDir = fs::path("report/tests");
    if (!fs::is_directory(outDir))
        outDir = fs::current_path();
    BenchAvlVsSet(outDir);
    BenchPriorityQueueVsStd(outDir);
    BenchLists(outDir);
    return 0;
}
