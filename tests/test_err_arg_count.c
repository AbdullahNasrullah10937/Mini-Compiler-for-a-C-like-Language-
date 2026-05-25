// Error 4: Wrong argument count
int add(int a, int b) {
    return a + b;
}

int main() {
    int result = add(1, 2, 3);   // ERROR: too many arguments (expects 2, got 3)
    int r2     = add(1);         // ERROR: too few arguments (expects 2, got 1)
    return 0;
}
