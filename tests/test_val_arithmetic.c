// =============================================================================
// test_val_arithmetic.c  —  VALID test for basic arithmetic & assignments
// =============================================================================

int main() {
    int a = 10;
    int b = 3;
    float x = 2.5;

    // Arithmetic
    int sum = a + b;
    int diff = a - b;
    int prod = a * b;
    int div = a / b;
    int mod = a % b;

    // Implicit promotion (int * float -> float)
    float result = a * x;

    // Compound assignment
    a += 5;
    b -= 1;
    a *= 2;

    // Increment / Decrement
    a++;
    b--;
    ++a;
    --b;

    cout << sum;
    cout << diff;
    cout << prod;
    cout << div;
    cout << mod;
    cout << result;
    cout << a;
    cout << b;

    return 0;
}
