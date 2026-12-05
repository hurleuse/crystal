// A program with more thread-local data than the loader's slot holds, which the loader has to refuse to host.
// volatile, or the compiler works the value out and the program has no thread-local data at all.
namespace {
    thread_local volatile char wide[0x2000]{1};
}

int main() {
    return wide[0x1FFF];
}
