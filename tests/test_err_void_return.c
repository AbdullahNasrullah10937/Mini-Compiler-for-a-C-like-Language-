// Error 8: void function returning a value
void test() {
    return 42;         // ERROR: void function must not return a value
}

int main() {
    test();
    return 0;
}
