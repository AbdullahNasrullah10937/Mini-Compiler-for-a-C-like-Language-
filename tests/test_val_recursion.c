// =============================================================================
// test_val_recursion.c  —  VALID test for recursive function calls
// =============================================================================

int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

int fibonacci(int n) {
    if (n <= 0) {
        return 0;
    }
    if (n == 1) {
        return 1;
    }
    return fibonacci(n - 1) + fibonacci(n - 2);
}

int main() {
    int fact5 = factorial(5);
    int fib6 = fibonacci(6);
    
    cout << fact5;
    cout << fib6;
    
    return 0;
}
