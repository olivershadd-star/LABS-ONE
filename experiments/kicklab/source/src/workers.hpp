// SPDX-License-Identifier: AGPL-3.0-or-later
// A few threads that share the tracks of one audio block between the cores.
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

namespace lab {

class Workers {
public:
    // `threads` helpers besides the calling thread.
    explicit Workers(int threads);
    ~Workers();
    Workers(const Workers&) = delete;
    Workers& operator=(const Workers&) = delete;
    int threads() const { return int(helpers.size()); }
    // Calls job(context, 0) to job(context, count - 1) and returns when all are
    // done. One caller at a time. Nothing is allocated.
    void run(int count, void (*job)(void*, int), void* context);
    static int available(); // helpers that this computer can use
    // Linux with cores set apart for audio (isolcpus): the kernel never moves a
    // thread there by itself. Place 0 is the audio thread, then the helpers.
    static void settle(int place);
    // "1-3" or "1,3": the cores of a list as the kernel writes it.
    static std::vector<int> coreList(const char* text);

private:
    class Signal;
    void loop(int index);
    bool work();
    std::unique_ptr<Signal> wake, finished;
    std::vector<std::thread> helpers;
    // Round, number of jobs and next job in one word: a helper that wakes up
    // late can never take a job of a round that is over.
    std::atomic<uint64_t> state{0};
    std::atomic<int> remaining{0};
    std::atomic<bool> alive{true};
    void (*task)(void*, int) = nullptr;
    void* argument = nullptr;
};

} // namespace lab
