// SPDX-License-Identifier: AGPL-3.0-or-later
#include "workers.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <cerrno>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#endif
#if defined(__SSE__) || defined(_M_X64)
#include <immintrin.h>
#define LAB_PAUSE() _mm_pause()
#else
#define LAB_PAUSE() std::this_thread::yield()
#endif

namespace lab {
class Workers::Signal {
public:
#ifdef _WIN32
    Signal() : handle(CreateSemaphoreW(nullptr, 0, 1 << 20, nullptr)) {}
    ~Signal() { CloseHandle(handle); }
    void post(int count) { ReleaseSemaphore(handle, count, nullptr); }
    void wait() { WaitForSingleObject(handle, INFINITE); }

private:
    HANDLE handle;
#else
    Signal() { sem_init(&handle, 0, 0); }
    ~Signal() { sem_destroy(&handle); }
    void post(int count) {
        while (count-- > 0)
            sem_post(&handle);
    }
    void wait() {
        while (sem_wait(&handle) != 0 && errno == EINTR) {
        }
    }

private:
    sem_t handle;
#endif
};

int Workers::available() {
    // One core stays with the calling thread. More than three helpers bring
    // nothing to eight tracks.
    return std::clamp(int(std::thread::hardware_concurrency()) - 1, 0, 3);
}
Workers::Workers(int threads) : wake(std::make_unique<Signal>()), finished(std::make_unique<Signal>()) {
    for (int i = 0; i < threads; ++i)
        helpers.emplace_back([this, i] { loop(i); });
}
Workers::~Workers() {
    alive = false;
    wake->post(threads());
    for (auto& helper : helpers)
        helper.join();
}
bool Workers::work() {
    auto now = state.load(std::memory_order_acquire);
    for (;;) {
        const int next = int(now & 0xff), count = int((now >> 8) & 0xff);
        if (next >= count)
            return false;
        if (state.compare_exchange_weak(now, now + 1, std::memory_order_acq_rel, std::memory_order_acquire)) {
            task(argument, next);
            // The last job done tells the caller, who may be asleep.
            if (remaining.fetch_sub(1, std::memory_order_acq_rel) == 1)
                finished->post(1);
            now = state.load(std::memory_order_acquire);
        }
    }
}
std::vector<int> Workers::coreList(const char* text) {
    std::vector<int> cores;
    while (*text >= '0' && *text <= '9') {
        char* end = nullptr;
        const long first = std::strtol(text, &end, 10);
        long last = first;
        if (*end == '-')
            last = std::strtol(end + 1, &end, 10);
        for (long core = first; core <= last && core < 1024; ++core)
            cores.push_back(int(core));
        text = *end == ',' ? end + 1 : end;
    }
    return cores;
}
void Workers::settle(int place) {
#ifndef _WIN32
    char text[128] = {};
    if (auto* file = std::fopen("/sys/devices/system/cpu/isolated", "r")) {
        if (!std::fgets(text, sizeof text, file))
            text[0] = 0;
        std::fclose(file);
    }
    const auto cores = coreList(text);
    if (place < 0 || place >= int(cores.size()))
        return;
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cores[size_t(place)], &set);
    pthread_setaffinity_np(pthread_self(), sizeof set, &set);
#else
    (void)place;
#endif
}
void Workers::loop(int index) {
    settle(index + 1);
#ifdef _WIN32
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
#else
    // Just under the audio thread. Without the right to do so the helpers run
    // like any other thread.
    sched_param priority{};
    priority.sched_priority = 59;
    pthread_setschedparam(pthread_self(), SCHED_FIFO, &priority);
#endif
#if defined(__SSE__) || defined(_M_X64)
    _mm_setcsr(_mm_getcsr() | 0x8040); // fading tails must not slow down the CPU
#endif
    for (;;) {
        wake->wait();
        if (!alive)
            return;
        work();
    }
}
void Workers::run(int count, void (*job)(void*, int), void* context) {
    if (count <= 0)
        return;
    count = std::min(count, 255);
    if (count == 1 || helpers.empty()) {
        for (int i = 0; i < count; ++i)
            job(context, i);
        return;
    }
    task = job;
    argument = context;
    remaining.store(count, std::memory_order_relaxed);
    const auto round = (state.load(std::memory_order_relaxed) >> 16) + 1;
    state.store(round << 16 | uint64_t(count) << 8, std::memory_order_release);
    wake->post(std::min(count - 1, threads()));
    work();
    // The others are usually about to end: look for a moment before sleeping.
    for (int i = 0; i < 2000 && remaining.load(std::memory_order_acquire) > 0; ++i)
        LAB_PAUSE();
    finished->wait();
}
} // namespace lab
