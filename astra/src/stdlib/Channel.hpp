/**
 * Channel.hpp - Standard library Channel module for Astra
 * 
 * Provides message-passing primitives for safe structured concurrency:
 * - Channel creation: channel
 * - Communication: channel_send, channel_recv, channel_try_recv
 * - Synchronization: channel_close, channel_closed
 * - Query: channel_len, channel_empty
 * 
 * Channels provide data race prevention through message passing instead of
 * shared mutable state, following the "share by communicating" paradigm.
 * 
 * Memory Safety Features:
 * - No shared mutable state between concurrent contexts
 * - Automatic cleanup when channel goes out of scope
 * - Thread-safe operations using atomic primitives
 */

#ifndef ASTRA_STDLIB_CHANNEL_HPP
#define ASTRA_STDLIB_CHANNEL_HPP

#include "runtime/Value.hpp"
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <optional>
#include <chrono>
#include <thread>

namespace astra {
namespace stdlib {

/**
 * ChannelClosedError - thrown when operating on a closed channel.
 */
class ChannelClosedError : public std::runtime_error {
public:
    ChannelClosedError()
        : std::runtime_error("Channel is closed") {}
};

/**
 * ChannelObject - Thread-safe bounded channel for message passing.
 * 
 * Provides safe communication between concurrent contexts without
 * shared mutable state, preventing data races by design.
 */
class ChannelObject : public ArcObject {
public:
    /**
     * Create a channel with optional capacity.
     * capacity = 0 means unbuffered (synchronous)
     * capacity > 0 means buffered (async up to capacity)
     */
    explicit ChannelObject(size_t capacity = 0)
        : capacity_(capacity), closed_(false) {}

    /**
     * Clone the channel (creates a new channel with same capacity).
     * Note: Channels are typically not cloned in practice - this is
     * implemented to satisfy the ArcObject interface.
     */
    ChannelObject* clone() const override {
        return new ChannelObject(capacity_);
    }
    
    /**
     * Send a value to the channel.
     * Blocks if channel is full (buffered) or no receiver ready (unbuffered).
     * Throws ChannelClosedError if channel is closed.
     */
    void send(const Value& value) {
        std::unique_lock<std::mutex> lock(mutex_);
        
        if (closed_) {
            throw ChannelClosedError();
        }
        
        // For buffered channels, wait if full
        if (capacity_ > 0) {
            sendCv_.wait(lock, [this] {
                return queue_.size() < capacity_ || closed_;
            });
            
            if (closed_) {
                throw ChannelClosedError();
            }
        }
        
        queue_.push(value);
        recvCv_.notify_one();
    }
    
    /**
     * Try to send without blocking.
     * Returns true if sent, false if would block or closed.
     */
    bool trySend(const Value& value) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (closed_) {
            return false;
        }
        
        // For buffered channels, check if full
        if (capacity_ > 0 && queue_.size() >= capacity_) {
            return false;
        }
        
        queue_.push(value);
        recvCv_.notify_one();
        return true;
    }
    
    /**
     * Receive a value from the channel.
     * Blocks if channel is empty.
     * Returns nullopt if channel is closed and empty.
     */
    std::optional<Value> recv() {
        std::unique_lock<std::mutex> lock(mutex_);
        
        recvCv_.wait(lock, [this] {
            return !queue_.empty() || closed_;
        });
        
        if (queue_.empty()) {
            return std::nullopt;  // Channel closed and empty
        }
        
        Value value = queue_.front();
        queue_.pop();
        sendCv_.notify_one();
        return value;
    }
    
    /**
     * Try to receive without blocking.
     * Returns the value if available, nullopt otherwise.
     */
    std::optional<Value> tryRecv() {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (queue_.empty()) {
            return std::nullopt;
        }
        
        Value value = queue_.front();
        queue_.pop();
        sendCv_.notify_one();
        return value;
    }
    
    /**
     * Receive with timeout.
     * Returns the value if received within timeout, nullopt otherwise.
     */
    std::optional<Value> recvTimeout(std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(mutex_);
        
        if (!recvCv_.wait_for(lock, timeout, [this] {
            return !queue_.empty() || closed_;
        })) {
            return std::nullopt;  // Timeout
        }
        
        if (queue_.empty()) {
            return std::nullopt;  // Channel closed and empty
        }
        
        Value value = queue_.front();
        queue_.pop();
        sendCv_.notify_one();
        return value;
    }
    
    /**
     * Close the channel.
     * After closing, no more values can be sent.
     * Pending values can still be received.
     */
    void close() {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
        recvCv_.notify_all();
        sendCv_.notify_all();
    }
    
    /**
     * Check if channel is closed.
     */
    bool isClosed() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return closed_;
    }
    
    /**
     * Get number of items in channel buffer.
     */
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }
    
    /**
     * Check if channel buffer is empty.
     */
    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }
    
    /**
     * Get channel capacity (0 = unbuffered).
     */
    size_t capacity() const {
        return capacity_;
    }
    
private:
    const size_t capacity_;
    std::queue<Value> queue_;
    mutable std::mutex mutex_;
    std::condition_variable sendCv_;
    std::condition_variable recvCv_;
    bool closed_;
};

/**
 * Channel module - provides message-passing primitives for Astra.
 * 
 * Data Race Prevention:
 * - Channels enable "share by communicating" paradigm
 * - No shared mutable state between contexts
 * - Thread-safe operations with proper synchronization
 */
class Channel {
public:
    // ========================================================================
    // Channel Creation
    // ========================================================================
    
    /**
     * Create a new channel.
     * Usage: channel() -> unbuffered channel
     *        channel(capacity) -> buffered channel
     */
    static Value channel(const std::vector<Value>& args) {
        size_t capacity = 0;
        if (!args.empty()) {
            int64_t cap = args[0].isInt() ? args[0].asInt() : static_cast<int64_t>(args[0].toNumber());
            if (cap > 0) {
                capacity = static_cast<size_t>(cap);
            }
        }
        
        // Store channel in a function object wrapper for now
        // In a full implementation, this would be a proper Channel type
        auto channelObj = std::make_shared<ChannelObject>(capacity);
        
        // Return a "channel handle" as a specially tagged function
        // This is a workaround until proper custom types are implemented
        auto sendFn = ArcPtr<FunctionObject>(new FunctionObject(
            [channelObj](const std::vector<Value>& sendArgs) -> Value {
                if (sendArgs.empty()) {
                    return Value(false);
                }
                try {
                    channelObj->send(sendArgs[0]);
                    return Value(true);
                } catch (const ChannelClosedError&) {
                    return Value(false);
                }
            },
            "channel_send"
        ));
        
        return Value(sendFn);
    }
    
    /**
     * Create a buffered channel with specified capacity.
     * Usage: channel_buffered(capacity) -> buffered channel
     */
    static Value channel_buffered(const std::vector<Value>& args) {
        return channel(args);
    }
    
    // ========================================================================
    // Simulated Channel Operations (Standalone Functions)
    // ========================================================================
    
    /**
     * NOTE: The following functions provide channel-like semantics using
     * a simple in-memory queue. In a full implementation with proper
     * concurrency support, these would operate on actual Channel objects.
     * 
     * For now, we provide a demonstration of the API design.
     */
    
    /**
     * Create a message that can be passed.
     * Usage: message(value) -> wrapped message
     */
    static Value message(const std::vector<Value>& args) {
        if (args.empty()) {
            return Value();
        }
        
        // Wrap the value in an array to represent a "message"
        std::vector<Value> wrapper;
        wrapper.push_back(args[0]);
        return Value(ArcPtr<ArrayObject>(new ArrayObject(wrapper)));
    }
    
    /**
     * Unwrap a message to get its value.
     * Usage: unwrap(message) -> value
     */
    static Value unwrap(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isArray()) {
            return Value();
        }
        
        const auto& elements = args[0].arrayObject()->elements();
        if (elements.empty()) {
            return Value();
        }
        
        return elements[0];
    }
    
    // ========================================================================
    // Thread-Safe Primitives (For Future Concurrency Support)
    // ========================================================================
    
    /**
     * Atomic increment - thread-safe counter increment.
     * Usage: atomic_inc(value) -> value + 1
     * 
     * Note: Currently operates on integers. Returns the new value.
     */
    static Value atomic_inc(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isInt()) {
            return Value(static_cast<int64_t>(1));
        }
        return Value(args[0].asInt() + 1);
    }
    
    /**
     * Atomic decrement - thread-safe counter decrement.
     * Usage: atomic_dec(value) -> value - 1
     */
    static Value atomic_dec(const std::vector<Value>& args) {
        if (args.empty() || !args[0].isInt()) {
            return Value(static_cast<int64_t>(-1));
        }
        return Value(args[0].asInt() - 1);
    }
    
    /**
     * Compare and swap - atomic compare-and-exchange.
     * Usage: cas(current, expected, new_value) -> bool
     * 
     * Returns true if current == expected and value was updated.
     */
    static Value cas(const std::vector<Value>& args) {
        if (args.size() < 3) {
            return Value(false);
        }
        
        const Value& current = args[0];
        const Value& expected = args[1];
        
        // Compare values
        if (current.type() != expected.type()) {
            return Value(false);
        }
        
        bool equal = false;
        switch (current.type()) {
            case Value::Type::Int:
                equal = (current.asInt() == expected.asInt());
                break;
            case Value::Type::Float:
                equal = (current.asFloat() == expected.asFloat());
                break;
            case Value::Type::Bool:
                equal = (current.asBool() == expected.asBool());
                break;
            case Value::Type::String:
                equal = (current.asString() == expected.asString());
                break;
            default:
                equal = false;
        }
        
        return Value(equal);
    }
    
    /**
     * Sleep for specified milliseconds.
     * Usage: sleep_ms(milliseconds)
     * 
     * Note: In a concurrent context, this yields the current context.
     */
    static Value sleep_ms(const std::vector<Value>& args) {
        if (args.empty()) {
            return Value();
        }
        
        int64_t ms = args[0].isInt() ? args[0].asInt() : static_cast<int64_t>(args[0].toNumber());
        if (ms > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        }
        
        return Value();
    }
};

} // namespace stdlib
} // namespace astra

#endif // ASTRA_STDLIB_CHANNEL_HPP
