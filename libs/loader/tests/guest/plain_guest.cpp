// A program without thread-local data, and so without a TLS directory. It ends with 0, which is all the loader's
// test asks of it.
int main() {
    return 0;
}
