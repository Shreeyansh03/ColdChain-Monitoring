// =============================================================================
// utils/ring_buffer.h — Fixed-capacity RAM circular buffer
//
// Header-only, pure C++ with no Arduino dependencies so it compiles in both
// the ESP32 target and the native unit test environment.
//
// Behaviour when full:
//   Pushing to a full buffer overwrites the OLDEST entry and advances the tail.
//   With a 2-second sample interval and capacity 10, the buffer holds
//   approximately 20 seconds of readings in RAM.  Readings in RAM do NOT
//   survive power loss or reboot.
// =============================================================================
#pragma once

#include <stddef.h>

template <typename T, size_t Capacity>
class RingBuffer {
public:
    static_assert(Capacity > 0, "RingBuffer Capacity must be greater than 0");

    RingBuffer() : _head(0), _tail(0), _count(0), _droppedCount(0) {}

    // Push an item into the buffer.
    // If the buffer is full, overwrites the oldest item and increments
    // the dropped counter.
    void push(const T& item) {
        _buffer[_head] = item;
        _head = (_head + 1) % Capacity;

        if (_count == Capacity) {
            _tail = (_tail + 1) % Capacity;
            _droppedCount++;
        } else {
            _count++;
        }
    }

    // Pop the oldest item from the buffer.
    // Returns false if the buffer is empty.
    bool pop(T& out) {
        if (_count == 0) {
            return false;
        }
        out = _buffer[_tail];
        _tail = (_tail + 1) % Capacity;
        _count--;
        return true;
    }

    // Peek at the oldest item without removing it.
    // Returns false if the buffer is empty.
    bool peek(T& out) const {
        if (_count == 0) {
            return false;
        }
        out = _buffer[_tail];
        return true;
    }

    void clear() {
        _head  = 0;
        _tail  = 0;
        _count = 0;
    }

    bool   isEmpty()      const { return _count == 0; }
    bool   isFull()       const { return _count == Capacity; }
    size_t size()         const { return _count; }
    size_t capacity()     const { return Capacity; }
    size_t droppedCount() const { return _droppedCount; }

private:
    T      _buffer[Capacity];
    size_t _head;
    size_t _tail;
    size_t _count;
    size_t _droppedCount;
};
