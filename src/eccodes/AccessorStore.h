/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace eccodes
{

class Accessor;

// Per-handle open-addressing hash map for accessor name lookups.
//
// Design:
// - Embedded fixed-size array (no heap allocation, zero-init by calloc).
// - A table that gets 3/4 full moves to a heap array of twice the size, so the
//   number of names is not limited and a probe always ends at an empty slot.
//   The owner of the store must call release() before freeing it.
// - 64-bit FNV-1a hash; matches by hash only (collision probability ~ 10^-15).
// - hash == 0 means "empty slot" (FNV-1a is OR'ed with 1 to ensure non-zero).
// - Thread-safe in the sense that distinct handles can be used from distinct
//   threads; the same handle must not be shared between threads (matches the
//   contract of grib_handle in develop branch).
class AccessorStore
{
public:
    static constexpr std::size_t CAPACITY = 1024;  // of the embedded array, power of 2
    static constexpr std::size_t MASK = CAPACITY - 1;

    struct Slot
    {
        std::uint64_t hash;
        Accessor* value;
    };

    static_assert((CAPACITY & MASK) == 0, "CAPACITY must be a power of 2");

    static inline std::uint64_t compute_hash(const char* s)
    {
        std::uint64_t h = 14695981039346656037ULL;
        for (; *s; ++s) {
            h ^= static_cast<unsigned char>(*s);
            h *= 1099511628211ULL;
        }
        return h | 1;  // ensure non-zero (0 = empty sentinel)
    }

    inline Accessor* get(const char* name) const
    {
        const std::uint64_t h = compute_hash(name);
        const Slot* slots = table();
        const std::size_t mask = capacity() - 1;
        std::size_t idx = h & mask;
        while (slots[idx].hash) {
            if (slots[idx].hash == h)
                return slots[idx].value;
            idx = (idx + 1) & mask;
        }
        return nullptr;
    }

    inline void add(const char* name, Accessor* accessor)
    {
        exchange(name, accessor);
    }

    // Insert-or-replace; returns the previous value (nullptr if new).
    inline Accessor* exchange(const char* name, Accessor* new_value)
    {
        const std::uint64_t h = compute_hash(name);
        Slot* slots = table();
        std::size_t mask = capacity() - 1;
        std::size_t idx = h & mask;
        while (slots[idx].hash) {
            if (slots[idx].hash == h) {
                Accessor* old = slots[idx].value;
                slots[idx].value = new_value;
                return old;
            }
            idx = (idx + 1) & mask;
        }
        if ((size_ + 1) * 4 > capacity() * 3) {
            // Never fill the table: the probe loops end at an empty slot
            grow();
            slots = table();
            mask = capacity() - 1;
            idx = h & mask;
            while (slots[idx].hash)
                idx = (idx + 1) & mask;
        }
        slots[idx].hash = h;
        slots[idx].value = new_value;
        ++size_;
        return nullptr;
    }

    void remove(const char* name)
    {
        const std::uint64_t h = compute_hash(name);
        Slot* slots = table();
        const std::size_t mask = capacity() - 1;
        std::size_t idx = h & mask;
        while (slots[idx].hash) {
            if (slots[idx].hash == h) {
                // Backward-shift deletion — preserves probe chains.
                std::size_t j = idx;
                for (;;) {
                    j = (j + 1) & mask;
                    if (!slots[j].hash) break;
                    const std::size_t k = slots[j].hash & mask;
                    if ((idx <= j) ? (k <= idx || k > j) : (k <= idx && k > j)) {
                        slots[idx] = slots[j];
                        idx = j;
                    }
                }
                slots[idx] = { 0, nullptr };
                --size_;
                return;
            }
            idx = (idx + 1) & mask;
        }
    }

    void clear()
    {
        std::memset(table(), 0, capacity() * sizeof(Slot));
        size_ = 0;
    }

    // Free the heap array, if any. The store is empty afterwards.
    void release()
    {
        delete[] heap_slots_;
        heap_slots_ = nullptr;
        heap_capacity_ = 0;
        clear();
    }

    template <typename F>
    void for_each(F&& func) const
    {
        const Slot* slots = table();
        const std::size_t n = capacity();
        for (std::size_t i = 0; i < n; ++i) {
            if (slots[i].hash)
                func(slots[i].value);
        }
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return heap_slots_ ? heap_capacity_ : CAPACITY; }

private:
    Slot* table() { return heap_slots_ ? heap_slots_ : slots_; }
    const Slot* table() const { return heap_slots_ ? heap_slots_ : slots_; }

    // Move all entries to a new heap array of twice the capacity.
    void grow()
    {
        const Slot* old_slots = table();
        const std::size_t old_capacity = capacity();
        const std::size_t new_capacity = old_capacity * 2;
        const std::size_t mask = new_capacity - 1;
        Slot* new_slots = new Slot[new_capacity];
        std::fill_n(new_slots, new_capacity, Slot{ 0, nullptr });  // empty table
        for (std::size_t i = 0; i < old_capacity; ++i) {
            if (old_slots[i].hash) {
                std::size_t idx = old_slots[i].hash & mask;
                while (new_slots[idx].hash)
                    idx = (idx + 1) & mask;
                new_slots[idx] = old_slots[i];
            }
        }
        delete[] heap_slots_;
        heap_slots_ = new_slots;
        heap_capacity_ = new_capacity;
    }

    Slot slots_[CAPACITY];  // zero-init by calloc = empty table
    std::size_t size_ = 0;
    Slot* heap_slots_ = nullptr;  // replaces slots_ once that is 3/4 full
    std::size_t heap_capacity_ = 0;
};

}  // namespace eccodes
