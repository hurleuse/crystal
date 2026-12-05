#pragma once

namespace crystal {
    // A lock made of the two functions that take and release it, for std::scoped_lock.
    struct Lockable {
        void (*enter)();
        void (*leave)();

        void lock() const {
            enter();
        }

        void unlock() const {
            leave();
        }
    };
}
