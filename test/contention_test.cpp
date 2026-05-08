#include <iostream>
#include <vector>
#include <thread>
#include <random>
#include <chrono>
#include <cstdlib>

/**
 * This function simulates the HNSW level generation logic.
 * In the actual bug, every call to rand() hits a global mutex in libc.
 */
void simulate_hnsw_work(int thread_id, int iterations) {
    long long coin_flips = 0;
    
    for (int i = 0; i < iterations; ++i) {
        // Simulating the HNSW "layer probability" logic:
        // While (rand() < threshold) level++;
        // This is the specific line causing the lock contention.
        while (std::rand() % 100 < 50) {
            coin_flips++;
            if (coin_flips > 1000) break; // Safety break
        }
    }
}

int main(int argc, char* argv[]) {
    int num_threads = (argc > 1) ? std::atoi(argv[1]) : 16;
    int work_load = 10000000; // 1M HNSW-style insertions per thread

    std::cout << "Starting reproduction with " << num_threads << " threads..." << std::endl;
    
    std::vector<std::thread> threads;
    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(simulate_hnsw_work, i, work_load);
    }

    for (auto& t : threads) {
        t.join();
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff = end - start;

    std::cout << "Total time with global rand(): " << diff.count() << " seconds" << std::endl;

    return 0;
}