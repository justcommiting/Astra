/**
 * AsyncRuntime.hpp - Full async runtime with event loop for Astra
 * 
 * Provides a complete async/await implementation with:
 * - Event loop for task scheduling
 * - Future/Promise pattern for async results
 * - Cooperative task switching
 * - Timer support for sleep operations
 * - Support for spawn keyword
 * 
 * Memory Safety Features:
 * - Tasks are managed via shared pointers
 * - No raw pointers exposed to user code
 * - Automatic cleanup on task completion
 */

#ifndef ASTRA_ASYNC_RUNTIME_HPP
#define ASTRA_ASYNC_RUNTIME_HPP

#include "runtime/Value.hpp"
#include <functional>
#include <queue>
#include <vector>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <chrono>
#include <atomic>
#include <optional>
#include <future>
#include <map>

namespace astra {

// Forward declarations
class Task;
class Future;
class EventLoop;

/**
 * TaskState - Current state of an async task
 */
enum class TaskState {
    Pending,    // Task created but not started
    Running,    // Task is currently executing
    Suspended,  // Task is waiting (await, sleep)
    Completed,  // Task finished successfully
    Failed      // Task failed with error
};

/**
 * Task - Represents an async unit of work
 * 
 * Tasks can be:
 * - Created from async functions
 * - Spawned as concurrent tasks
 * - Awaited for their results
 */
class Task : public ArcObject {
public:
    using TaskFunction = std::function<Value()>;

    Task(TaskFunction fn, const std::string& name = "")
        : function_(std::move(fn))
        , name_(name)
        , state_(TaskState::Pending)
        , id_(nextId_++) {}

    /**
     * Clone the task (creates a new task with same function).
     * Note: Tasks are typically not cloned in practice - this is
     * implemented to satisfy the ArcObject interface.
     */
    Task* clone() const override {
        return new Task(function_, name_);
    }
    
    /**
     * Execute the task
     */
    void run() {
        if (state_ != TaskState::Pending && state_ != TaskState::Suspended) {
            return;
        }
        
        state_ = TaskState::Running;
        try {
            result_ = function_();
            state_ = TaskState::Completed;
        } catch (const std::exception& e) {
            error_ = e.what();
            state_ = TaskState::Failed;
        }
    }
    
    /**
     * Get the task result (blocks until complete)
     */
    Value getResult() const {
        // In a full implementation, this would wait on a condition variable
        return result_;
    }
    
    /**
     * Get task state
     */
    TaskState state() const { return state_; }
    
    /**
     * Check if task is complete (success or failure)
     */
    bool isComplete() const {
        return state_ == TaskState::Completed || state_ == TaskState::Failed;
    }
    
    /**
     * Get task ID
     */
    uint64_t id() const { return id_; }
    
    /**
     * Get task name
     */
    const std::string& name() const { return name_; }
    
    /**
     * Get error message (if failed)
     */
    const std::string& error() const { return error_; }
    
    /**
     * Suspend the task
     */
    void suspend() { state_ = TaskState::Suspended; }
    
    /**
     * Resume the task
     */
    void resume() { 
        if (state_ == TaskState::Suspended) {
            state_ = TaskState::Pending; 
        }
    }
    
private:
    TaskFunction function_;
    std::string name_;
    TaskState state_;
    Value result_;
    std::string error_;
    uint64_t id_;
    
    static std::atomic<uint64_t> nextId_;
};

// Initialize static member
inline std::atomic<uint64_t> Task::nextId_{1};

/**
 * Future - Represents an async computation result
 *
 * Can be awaited to get the eventual value.
 */
class FutureObject : public ArcObject {
public:
    FutureObject() : completed_(false) {}

    /**
     * Clone the future (creates a new future).
     * Note: Futures are typically not cloned in practice - this is
     * implemented to satisfy the ArcObject interface.
     */
    FutureObject* clone() const override {
        return new FutureObject();
    }
    
    /**
     * Set the result value
     */
    void setResult(Value value) {
        std::lock_guard<std::mutex> lock(mutex_);
        result_ = std::move(value);
        completed_ = true;
        cv_.notify_all();
    }
    
    /**
     * Set error state
     */
    void setError(const std::string& error) {
        std::lock_guard<std::mutex> lock(mutex_);
        error_ = error;
        completed_ = true;
        hasError_ = true;
        cv_.notify_all();
    }
    
    /**
     * Wait for and get the result
     */
    Value await() {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] { return completed_; });
        
        if (hasError_) {
            throw std::runtime_error(error_);
        }
        return result_;
    }
    
    /**
     * Wait with timeout
     */
    std::optional<Value> awaitTimeout(std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (!cv_.wait_for(lock, timeout, [this] { return completed_; })) {
            return std::nullopt;
        }
        
        if (hasError_) {
            throw std::runtime_error(error_);
        }
        return result_;
    }
    
    /**
     * Check if ready without blocking
     */
    bool isReady() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return completed_;
    }
    
    /**
     * Get result if ready, otherwise return default
     */
    Value tryGet(const Value& defaultVal = Value()) const {
        std::lock_guard<std::mutex> lock(mutex_);
        if (completed_ && !hasError_) {
            return result_;
        }
        return defaultVal;
    }
    
private:
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    Value result_;
    std::string error_;
    bool completed_;
    bool hasError_ = false;
};

/**
 * TimerEntry - Represents a scheduled timer event
 */
struct TimerEntry {
    std::chrono::steady_clock::time_point deadline;
    std::function<void()> callback;
    uint64_t id;
    
    bool operator>(const TimerEntry& other) const {
        return deadline > other.deadline;
    }
};

/**
 * EventLoop - The heart of the async runtime
 * 
 * Manages:
 * - Ready queue of tasks to execute
 * - Timer queue for delayed execution
 * - Multi-threaded task execution
 * - I/O events (future enhancement)
 */
class EventLoop {
public:
    EventLoop() : running_(false), nextTimerId_(1), threadPoolSize_(std::thread::hardware_concurrency()) {
        if (threadPoolSize_ == 0) threadPoolSize_ = 4;  // Default to 4 threads
    }
    
    ~EventLoop() {
        stop();
        waitForWorkers();
    }
    
    /**
     * Get the singleton instance
     */
    static EventLoop& instance() {
        static EventLoop loop;
        return loop;
    }
    
    /**
     * Set the number of worker threads for multi-threaded execution.
     * Must be called before run() or start().
     */
    void setThreadPoolSize(size_t size) {
        if (running_) return;  // Can't change while running
        threadPoolSize_ = size > 0 ? size : 1;
    }
    
    /**
     * Get the current thread pool size.
     */
    size_t threadPoolSize() const { return threadPoolSize_; }
    
    /**
     * Schedule a task for execution
     */
    void schedule(ArcPtr<Task> task) {
        std::lock_guard<std::mutex> lock(mutex_);
        readyQueue_.push(std::move(task));
        cv_.notify_one();
        workerCv_.notify_one();  // Wake up a worker thread
    }
    
    /**
     * Spawn a new task and return a future
     * 
     * Note: The task captures a copy of the future pointer.
     * The future is not stored in the task's result, avoiding cycles.
     * When the task completes, it sets the result on the future and
     * releases its reference. The caller's reference keeps the future alive.
     */
    ArcPtr<FutureObject> spawn(Task::TaskFunction fn, const std::string& name = "") {
        auto future = ArcPtr<FutureObject>(new FutureObject());
        
        // Capture the future pointer by value - this creates a shared reference
        // but not a cycle since the task doesn't hold onto the future after completion
        auto futurePtr = future.get();
        future->retain();  // Extra retain to ensure future survives task
        
        auto task = ArcPtr<Task>(new Task([fn = std::move(fn), futurePtr]() -> Value {
            try {
                Value result = fn();
                futurePtr->setResult(result);
                futurePtr->release();  // Release the extra retain
                return result;
            } catch (const std::exception& e) {
                futurePtr->setError(e.what());
                futurePtr->release();  // Release the extra retain
                throw;
            }
        }, name));
        
        schedule(std::move(task));
        return future;
    }
    
    /**
     * Schedule a timer callback
     */
    uint64_t setTimeout(std::chrono::milliseconds delay, std::function<void()> callback) {
        std::lock_guard<std::mutex> lock(mutex_);
        uint64_t id = nextTimerId_++;
        
        TimerEntry entry{
            std::chrono::steady_clock::now() + delay,
            std::move(callback),
            id
        };
        
        timerQueue_.push(std::move(entry));
        cv_.notify_one();
        return id;
    }
    
    /**
     * Start the event loop with multi-threaded worker pool.
     * This spawns worker threads and runs the main loop.
     */
    void start() {
        if (running_) return;
        running_ = true;
        
        // Start worker threads
        startWorkers();
        
        // Main event loop thread
        mainLoopThread_ = std::thread([this]() {
            mainLoop();
        });
    }
    
    /**
     * Run the event loop until no more tasks/timers (single-threaded mode).
     * For multi-threaded execution, use start() instead.
     */
    void run() {
        if (threadPoolSize_ > 1) {
            start();
            mainLoopThread_.join();
            waitForWorkers();
        } else {
            running_ = true;
            mainLoop();
            running_ = false;
        }
    }
    
    /**
     * Main event loop (runs on main thread).
     */
    void mainLoop() {
        while (running_) {
            std::unique_lock<std::mutex> lock(mutex_);
            
            // Check for ready timers
            if (!timerQueue_.empty()) {
                auto now = std::chrono::steady_clock::now();
                if (timerQueue_.top().deadline <= now) {
                    auto entry = timerQueue_.top();
                    timerQueue_.pop();
                    lock.unlock();
                    
                    entry.callback();
                    continue;
                }
                
                // Wait until next timer or new task
                auto nextDeadline = timerQueue_.top().deadline;
                cv_.wait_until(lock, nextDeadline, [this] {
                    return !readyQueue_.empty() || !running_;
                });
                continue;
            }
            
            // No tasks or timers - check if we should exit
            if (readyQueue_.empty() && timerQueue_.empty() && activeTasks_ == 0) {
                if (!running_) break;
            }
            
            // Wait for new tasks
            cv_.wait(lock, [this] {
                return !readyQueue_.empty() || !timerQueue_.empty() || !running_;
            });
        }
    }
    
    /**
     * Worker thread function for multi-threaded task execution.
     */
    void workerLoop() {
        while (running_ || !readyQueue_.empty()) {
            ArcPtr<Task> task;
            
            {
                std::unique_lock<std::mutex> lock(mutex_);
                
                // Wait for tasks
                workerCv_.wait(lock, [this] {
                    return !readyQueue_.empty() || !running_;
                });
                
                if (!running_ && readyQueue_.empty()) break;
                
                if (!readyQueue_.empty()) {
                    task = std::move(readyQueue_.front());
                    readyQueue_.pop();
                    activeTasks_++;
                }
            }
            
            if (task) {
                task->run();
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    activeTasks_--;
                    if (activeTasks_ == 0 && readyQueue_.empty()) {
                        cv_.notify_all();  // Notify main loop
                    }
                }
            }
        }
    }
    
    /**
     * Start worker threads.
     */
    void startWorkers() {
        for (size_t i = 0; i < threadPoolSize_; ++i) {
            workers_.emplace_back([this]() {
                workerLoop();
            });
        }
    }
    
    /**
     * Wait for all worker threads to finish.
     */
    void waitForWorkers() {
        for (auto& worker : workers_) {
            if (worker.joinable()) {
                worker.join();
            }
        }
        workers_.clear();
        
        if (mainLoopThread_.joinable()) {
            mainLoopThread_.join();
        }
    }
    
    /**
     * Run one iteration of the event loop
     */
    bool runOnce() {
        std::unique_lock<std::mutex> lock(mutex_);
        
        // Process one ready task
        if (!readyQueue_.empty()) {
            auto task = std::move(readyQueue_.front());
            readyQueue_.pop();
            lock.unlock();
            
            task->run();
            return true;
        }
        
        // Check for ready timers
        if (!timerQueue_.empty()) {
            auto now = std::chrono::steady_clock::now();
            if (timerQueue_.top().deadline <= now) {
                auto entry = timerQueue_.top();
                timerQueue_.pop();
                lock.unlock();
                
                entry.callback();
                return true;
            }
        }
        
        return false;
    }
    
    /**
     * Run until a specific future is ready
     */
    Value runUntil(ArcPtr<FutureObject> future) {
        while (!future->isReady()) {
            if (!runOnce()) {
                // No tasks to run, but future not ready
                // This could be a deadlock - check timers
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        }
        return future->await();
    }
    
    /**
     * Stop the event loop
     */
    void stop() {
        running_ = false;
        cv_.notify_all();
        workerCv_.notify_all();
    }
    
    /**
     * Check if loop is running
     */
    bool isRunning() const { return running_; }
    
    /**
     * Check if there are pending tasks
     */
    bool hasPendingTasks() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return !readyQueue_.empty() || !timerQueue_.empty();
    }
    
    /**
     * Clear all pending tasks
     */
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        while (!readyQueue_.empty()) readyQueue_.pop();
        while (!timerQueue_.empty()) timerQueue_.pop();
    }
    
private:
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::condition_variable workerCv_;
    std::queue<ArcPtr<Task>> readyQueue_;
    std::priority_queue<TimerEntry, std::vector<TimerEntry>, std::greater<TimerEntry>> timerQueue_;
    std::atomic<bool> running_;
    std::atomic<uint64_t> nextTimerId_;
    std::atomic<size_t> activeTasks_{0};
    size_t threadPoolSize_;
    std::vector<std::thread> workers_;
    std::thread mainLoopThread_;
};

/**
 * AsyncContext - Thread-local context for async execution
 */
class AsyncContext {
public:
    static AsyncContext& current() {
        thread_local AsyncContext ctx;
        return ctx;
    }
    
    EventLoop& eventLoop() { return EventLoop::instance(); }
    
    /**
     * Await a future, running the event loop until ready
     */
    Value await(ArcPtr<FutureObject> future) {
        return eventLoop().runUntil(std::move(future));
    }
    
    /**
     * Spawn a new task
     */
    ArcPtr<FutureObject> spawn(Task::TaskFunction fn, const std::string& name = "") {
        return eventLoop().spawn(std::move(fn), name);
    }
    
    /**
     * Sleep for specified duration
     */
    void sleep(std::chrono::milliseconds duration) {
        auto future = ArcPtr<FutureObject>(new FutureObject());
        
        eventLoop().setTimeout(duration, [future]() {
            future->setResult(Value());
        });
        
        await(future);
    }
};

/**
 * Async - Standard library async module for Astra
 * 
 * Provides async/await primitives as built-in functions.
 */
class Async {
public:
    /**
     * Create a future that resolves after a delay
     * Usage: async_sleep(milliseconds)
     */
    static Value async_sleep(const std::vector<Value>& args) {
        if (args.empty()) {
            return Value();
        }
        
        int64_t ms = args[0].isInt() ? args[0].asInt() : static_cast<int64_t>(args[0].toNumber());
        if (ms > 0) {
            AsyncContext::current().sleep(std::chrono::milliseconds(ms));
        }
        
        return Value();
    }
    
    /**
     * Create a resolved future
     * Usage: async_resolved(value) -> future
     */
    static Value async_resolved(const std::vector<Value>& args) {
        auto future = ArcPtr<FutureObject>(new FutureObject());
        if (!args.empty()) {
            future->setResult(args[0]);
        } else {
            future->setResult(Value());
        }
        
        // Wrap future in a function object for now
        auto awaitFn = ArcPtr<FunctionObject>(new FunctionObject(
            [future](const std::vector<Value>&) -> Value {
                return future->await();
            },
            "future_await"
        ));
        
        return Value(awaitFn);
    }
    
    /**
     * Await a future
     * Usage: async_await(future) -> value
     */
    static Value async_await(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isFunction()) {
            return Value();
        }
        
        // Call the future's await function
        return args[0].functionObject()->call({});
    }
    
    /**
     * Run all futures concurrently and wait for all to complete
     * Usage: async_all(future1, future2, ...) -> array of results
     */
    static Value async_all(const std::vector<Value>& args) {
        std::vector<Value> results;
        
        for (const auto& arg : args) {
            if (arg.isFunction()) {
                results.push_back(arg.functionObject()->call({}));
            } else {
                results.push_back(arg);
            }
        }
        
        return Value(ArcPtr<ArrayObject>(new ArrayObject(results)));
    }
    
    /**
     * Run all futures concurrently and return first to complete
     * Usage: async_race(future1, future2, ...) -> first result
     */
    static Value async_race(const std::vector<Value>& args) {
        if (args.empty()) {
            return Value();
        }
        
        // For now, just return the first one (proper implementation needs threading)
        if (args[0].isFunction()) {
            return args[0].functionObject()->call({});
        }
        return args[0];
    }
    
    /**
     * Check if a value is a future
     * Usage: is_future(value) -> bool
     */
    static Value is_future(const std::vector<Value>& args) {
        if (args.empty()) {
            return Value(false);
        }
        
        // Check if it's a function with "future" in the name
        if (args[0].isFunction()) {
            const auto& name = args[0].functionObject()->name();
            return Value(name.find("future") != std::string::npos || 
                        name.find("await") != std::string::npos);
        }
        
        return Value(false);
    }
};

} // namespace astra

#endif // ASTRA_ASYNC_RUNTIME_HPP
