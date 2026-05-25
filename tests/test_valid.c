// =============================================================================
// test_valid.c  —  VALID test cases for the Mini C-like Compiler
// =============================================================================
// PURPOSE  : Demonstrate every language feature compiling without errors.
// EXPECTED : All 4 phases PASS.  TAC (Three-Address Code) is generated.
// FEATURES : Variables, Arithmetic, If-Else, While, For, Functions,
//            Recursion, Nested Scopes, Logical Ops, cin/cout, Break/Continue
// =============================================================================

// ─── Feature 1: Basic variable declarations & arithmetic ───────────────────
int main() {
    int   a = 10;
    int   b = 20;
    float c = 3.14;
    bool  flag = true;

    int   sum     = a + b;        // integer addition
    float product = c * 2;        // float * int  (implicit promotion)

    cout << sum;
    cout << product;

    // ─── Feature 2: If-Else ──────────────────────────────────────────────
    if (a < b) {
        cout << a;
    } else {
        cout << b;
    }

    // ─── Feature 3: While loop ───────────────────────────────────────────
    int i = 0;
    while (i < 5) {
        cout << i;
        i = i + 1;
    }

    // ─── Feature 4: For loop ─────────────────────────────────────────────
    int j;
    for (j = 0; j < 10; j = j + 1) {
        int doubled = j * 2;
        cout << doubled;
    }

    // ─── Feature 5: Nested If-Else ───────────────────────────────────────
    int x = 15;
    if (x > 10) {
        if (x > 20) {
            cout << x;
        } else {
            int y = x - 10;
            cout << y;
        }
    }

    // ─── Feature 6: Compound assignment operators ─────────────────────────
    int n = 100;
    n += 50;
    n -= 20;
    n *= 2;

    // ─── Feature 7: Logical operators (&&, ||, !) ────────────────────────
    bool result = (a > 0) && (b > 0);
    bool either = (a > 100) || (b > 10);
    bool neg    = !flag;

    // ─── Feature 8: cin input ────────────────────────────────────────────
    int userInput;
    cin >> userInput;
    cout << userInput;

    // ─── Feature 9: Increment / Decrement (prefix & postfix) ─────────────
    int counter = 0;
    counter++;
    counter--;
    ++counter;

    // ─── Feature 10: Nested scopes ───────────────────────────────────────
    {
        int inner = 42;
        cout << inner;
        {
            int deep = inner + 1;
            cout << deep;
        }
    }

    return 0;
}

// ─── Feature 11: Recursive function ──────────────────────────────────────────
int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

// ─── Feature 12: Function with multiple parameters ────────────────────────────
float add(float x, float y) {
    return x + y;
}

// ─── Feature 13: Boolean-returning function ───────────────────────────────────
bool isEven(int n) {
    int remainder = n % 2;
    if (remainder == 0) {
        return true;
    }
    return false;
}

// ─── Feature 14: Void function ────────────────────────────────────────────────
void printNumber(int n) {
    cout << n;
    return;
}

// ─── Feature 15: For loop with break & continue ───────────────────────────────
int loopTest() {
    int sum = 0;
    for (int k = 0; k < 100; k = k + 1) {
        if (k == 50) {
            break;
        }
        if (k % 2 == 0) {
            continue;
        }
        sum = sum + k;
    }
    return sum;
}
