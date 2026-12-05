#include <windows.h>

#include <corecrt_startup.h>

// The program the loader's tests host. It stands for a game, so it includes what it uses and knows nothing of the
// repository. It ends with 0 only when it found everything a hosted game relies on: its thread-local values on every
// thread, the import the test replaced, and its exit handlers run when it exits.
namespace {
    thread_local int counter = 41;
    thread_local char padding[300]{};
    thread_local int last = 7;

    bool thread_locals_hold() {
        return counter == 41 and padding[299] == 0 and last == 7 and ++counter == 42;
    }

    DWORD WINAPI on_another_thread(void* const held) {
        *static_cast<bool*>(held) = thread_locals_hold();

        return 0;
    }
}

int main() {
    if (not thread_locals_hold()) {
        return 2;
    }

    bool held{};
    const auto thread = ::CreateThread(nullptr, 0, on_another_thread, &held, 0, nullptr);

    if (thread == nullptr or ::WaitForSingleObject(thread, INFINITE) != WAIT_OBJECT_0 or not held or counter != 42) {
        return 3;
    }

    if (::GetSystemDefaultLangID() != 0x1234) {
        return 4;
    }

    ::_crt_atexit([] {
        ::ExitProcess(0);
    });

    return 5;
}
