//
// Created by stasv on 22/11/2025.
//

#pragma once
#include <thread>
#include <mutex>
#include <queue>
#include <functional>
#include <vector>
#include <atomic>
#include <condition_variable>

using std::function, std::pair, std::vector;

template<typename T>
class ThreadPool {
    std::queue<pair<function<void(vector<T>)>, vector<T> > > task_queue_{};
    vector<std::thread> thread_pool_;
    std::atomic<bool> terminate_;
    std::mutex queue_mtx_;
    std::condition_variable cv;

    const int thread_number_{};

    void run();

    void clear_queue();

public:
    explicit ThreadPool(int thread_number);

    void add_task(function<void(vector<T>)>, vector<T>);

    void stop_pool();

    void terminate_pool();

    ~ThreadPool();
};


template<typename T>
ThreadPool<T>::ThreadPool(const int thread_number) : thread_number_(thread_number) {
    run();
}

template<typename T>
void ThreadPool<T>::run() {
    for (int i{}; i < thread_number_; i++) {
        thread_pool_.emplace_back([this] {
                while (true) {
                    std::unique_lock<std::mutex> ul{queue_mtx_};
                    cv.wait(ul, [this] { return  terminate_.load() || !task_queue_.empty(); });

                    if (terminate_.load() && task_queue_.empty())
                        break;

                    auto p = task_queue_.front();
                    task_queue_.pop();
                    ul.unlock();

                    p.first(p.second);
                }
            }
        );
    }
}


template<typename T>
void ThreadPool<T>::add_task(function<void(vector<T>)> f, vector<T> v) {
    pair<function<void(vector<T>)>, vector<T> > p = {std::move(f), std::move(v)};
    std::lock_guard<std::mutex> lg{queue_mtx_};

    task_queue_.push(std::move(p));

    cv.notify_one();
}


template<typename T>
void ThreadPool<T>::stop_pool() {
    clear_queue();
}

template<typename T>
void ThreadPool<T>::terminate_pool() {
    terminate_.store(true);
}


template<typename T>
void ThreadPool<T>::clear_queue() {
    std::lock_guard<std::mutex> lg{queue_mtx_};
    std::queue<pair<function<void(vector<T>)>, vector<T> > > new_queue;
    task_queue_.swap(new_queue);
}

template<typename T>
ThreadPool<T>::~ThreadPool() {
    terminate_pool();

    cv.notify_all();
    for (auto &th: thread_pool_)
        th.join();
}
