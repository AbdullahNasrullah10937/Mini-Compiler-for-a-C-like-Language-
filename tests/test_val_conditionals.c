// =============================================================================
// test_val_conditionals.c  —  VALID test for conditional statements (if-else)
// =============================================================================

int main() {
    int x = 42;
    int y = 24;

    // Simple if-else
    if (x > y) {
        cout << x;
    } else {
        cout << y;
    }

    // Nested if-else with comparison operators
    if (x == 42) {
        if (y <= 30) {
            if (x != y) {
                cout << 1;
            } else {
                cout << 0;
            }
        }
    } else {
        cout << 999;
    }

    // Single branch if
    if (x >= y) {
        cout << 100;
    }

    return 0;
}
