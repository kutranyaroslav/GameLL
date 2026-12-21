#include "JobSystem.h"
#include "dev/Profiler.h"
#include <cstdlib>
#include <stdexcept>
#include <string>

namespace {
    using Clock = std::chrono::steady_clock;
    thread_local JobSystem *active = nullptr;
    long long Elapsed(Clock::time_point start) {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
    }
}

unsigned JobSystem::DefaultWorkers() {
    const unsigned cores = std::thread::hardware_concurrency();
    const unsigned available = cores > 1 ? cores - 1 : 0;
    if (const char *value = std::getenv("GAMELL_WORKERS")) {
        char *end = nullptr;
        const auto n = std::strtoul(value,&end,10);
        if (end != value && !*end && n <= 8) { return std::min(available,unsigned(n)); }
    }
    return std::min(available,4u);
}

JobSystem::JobSystem(unsigned workers) {
    try {
        for (; m_count < workers; ++m_count) {
            m_threads.emplace_back(&JobSystem::Worker,this,m_count);
        }
    } catch (...) {
        Shutdown();
        throw;
    }
}

JobSystem::~JobSystem() { Shutdown(); }

void JobSystem::Submit(Group &group, std::function<void()> fn) {
    Schedule(group,std::move(fn),!m_count || active == this);
}

void JobSystem::Schedule(Group &group, std::function<void()> fn, bool immediate) {
    GAMELL_PROFILE_SCOPE("Jobs / submit");
#ifdef TRACY_ENABLE
    const auto start = Clock::now();
#endif
    Task task{group.state,std::move(fn)};
    {
        std::lock_guard<std::mutex> pool(m_mutex);
        if (m_stop) { throw std::logic_error("JobSystem stopped"); }
        std::lock_guard<std::mutex> lock(group.state->mutex);
        if (group.state->sealed) { throw std::logic_error("Group already sealed"); }
        if (!immediate) { m_queue.push_back(std::move(task)); }
        m_peakQueued = std::max(m_peakQueued, m_queue.size());
        ++group.state->pending;
        ++m_pending;
    }
#ifdef TRACY_ENABLE
    m_submitNs.fetch_add(Elapsed(start), std::memory_order_relaxed);
#endif
    if (immediate) { Execute(std::move(task),false); }
    else { m_ready.notify_one(); }
}

void JobSystem::Worker(unsigned index) {
    const auto name = "GameLL / Worker " + std::to_string(index+1);
    GAMELL_PROFILE_THREAD(name.c_str());
    for (;;) {
        Task task;
        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_ready.wait(lock,[this]{ return m_stop || !m_queue.empty(); });
            if (m_queue.empty()) { return; }
            task = std::move(m_queue.front());
            m_queue.pop_front();
            m_peakRunning = std::max(m_peakRunning, ++m_running);
        }
        Execute(std::move(task),true);
    }
}

void JobSystem::Execute(Task task, bool worker) {
    GAMELL_PROFILE_SCOPE("Jobs / execute");
    const auto start = Clock::now();
    auto *previous = active;
    active = this;
    std::exception_ptr error;
    try { task.fn(); } catch (...) { error = std::current_exception(); }
    task.fn = {}; // release all captures before allowing Wait to return
    active = previous;
    if (worker) { m_busyNs.fetch_add(Elapsed(start),std::memory_order_relaxed); }
    ++m_jobs;
    {
        std::lock_guard<std::mutex> pool(m_mutex);
        if (worker) { --m_running; }
        if (!--m_pending && m_stop) { m_idle.notify_all(); }
    }
    {
        std::lock_guard<std::mutex> lock(task.state->mutex);
        if (error && !task.state->error) { task.state->error = error; }
        if (!--task.state->pending) { task.state->done.notify_all(); }
    }
}

void JobSystem::Wait(Group &group) {
    auto &state = *group.state;
    std::unique_lock<std::mutex> lock(state.mutex);
    if (active == this && state.pending) { throw std::logic_error("Worker cannot block on its own pool"); }
    state.sealed = true;
    if (state.pending) {
        GAMELL_PROFILE_SCOPE("Jobs / barrier");
        const auto start = Clock::now();
        state.done.wait(lock,[&]{ return state.pending == 0; });
        m_waitNs.fetch_add(Elapsed(start),std::memory_order_relaxed);
    }
    if (state.error) { std::rethrow_exception(state.error); }
}

void JobSystem::Shutdown() {
    if (active == this) { throw std::logic_error("Shutdown requires owner thread"); }
    std::lock_guard<std::mutex> shutdown(m_stopMutex);
    {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_stop = true;
        m_ready.notify_all();
        m_idle.wait(lock,[this]{ return m_pending == 0; });
    }
    for (auto &t : m_threads) { if (t.joinable()) { t.join(); } }
}

JobSystem::Stats JobSystem::Sample() {
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto now = Clock::now();
    const double interval = std::chrono::duration<double,std::milli>(now-m_sample).count();
    m_sample = now;
    const auto ms = m_busyNs.exchange(0)/1.e6;
    const auto queued = m_peakQueued, running = m_peakRunning;
    m_peakQueued = m_queue.size();
    m_peakRunning = m_running;
    return {m_jobs.exchange(0),m_pending,ms,m_waitNs.exchange(0)/1.e6,
        interval > 0 && m_count ? std::min(100.,100.*ms/(interval*m_count)) : 0.,
        m_queue.size(),queued,running,m_submitNs.exchange(0)/1.e6};
}

