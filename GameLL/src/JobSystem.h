#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

// Single-use groups. A Wait seals the group, drains it and rethrows the first failure.
// A caller that captures references must keep them alive through Wait.
class JobSystem {
    struct State {
        std::mutex mutex;
        std::condition_variable done;
        std::size_t pending = 0;
        bool sealed = false;
        std::exception_ptr error;
    };
public:
    class Group {
        friend class JobSystem;
        std::shared_ptr<State> state = std::make_shared<State>();
    public:
        Group() = default;
        Group(const Group &) = delete;
        Group &operator=(const Group &) = delete;
    };
    struct Stats {
        std::size_t jobs, pending;
        double workerMs, waitMs, utilization;
        std::size_t queued, peakQueued, peakRunning;
        double submitMs;
    };

    static unsigned DefaultWorkers();
    explicit JobSystem(unsigned workers = DefaultWorkers());
    ~JobSystem();
    JobSystem(const JobSystem &) = delete;
    JobSystem &operator=(const JobSystem &) = delete;
    unsigned Workers() const { return m_count; }
    void Submit(Group &group, std::function<void()> fn);
    void Wait(Group &group);
    void Shutdown();
    Stats Sample();

    // Half-open disjoint intervals. Caller participates, including the serial path.
    // The barrier also runs on exceptions so captures cannot outlive this invocation.
    template<class F>
    void ParallelFor(std::size_t count, std::size_t grain, F fn) {
        if (!count) { return; }
        grain = std::max<std::size_t>(grain,1);
        const auto parts = std::min<std::size_t>(m_count + 1, 1 + (count-1)/grain);
        Group group;
        const auto slice = count/parts, extra = count%parts;
        std::size_t begin = 0;
        try {
            for (std::size_t i = 0; i+1 < parts; ++i) {
                const auto end = begin+slice+(i < extra);
                Submit(group,[begin,end,&fn] { fn(begin,end); });
                begin = end;
            }
            if (parts == 1) {
                SubmitInline(group,[&] { fn(0,count); });
            } else {
                fn(begin,count);
            }
        } catch (...) {
            const auto failure = std::current_exception();
            try { Wait(group); } catch (...) {}
            std::rethrow_exception(failure);
        }
        Wait(group);
    }

private:
    struct Task { std::shared_ptr<State> state; std::function<void()> fn; };
    void Worker(unsigned index);
    void Execute(Task task, bool worker);
    void Schedule(Group &, std::function<void()>, bool immediate);
    void SubmitInline(Group &group, std::function<void()> fn) { Schedule(group,std::move(fn),true); }
    std::mutex m_mutex, m_stopMutex;
    std::condition_variable m_ready, m_idle;
    std::deque<Task> m_queue;
    std::vector<std::thread> m_threads;
    unsigned m_count = 0;
    bool m_stop = false;
    std::size_t m_pending = 0;
    std::size_t m_peakQueued = 0, m_running = 0, m_peakRunning = 0;
    std::atomic<long long> m_submitNs{0};
    std::atomic<long long> m_busyNs{0}, m_waitNs{0};
    std::atomic<std::size_t> m_jobs{0};
    std::chrono::steady_clock::time_point m_sample = std::chrono::steady_clock::now();
};

