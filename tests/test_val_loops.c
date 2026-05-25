// =============================================================================
// test_val_loops.c  —  VALID test for while & for loops with control flow
// =============================================================================

int main() {
    // While loop
    int count = 0;
    while (count < 5) {
        cout << count;
        count = count + 1;
    }

    // For loop with local loop variable declaration
    int sum = 0;
    for (int i = 0; i < 10; i = i + 1) {
        if (i % 2 == 0) {
            continue;
        }
        sum = sum + i;
    }
    cout << sum;

    // Loop with break
    int limit = 10;
    for (int j = 0; j < limit; j = j + 1) {
        if (j == 5) {
            break;
        }
        cout << j;
    }

    return 0;
}
