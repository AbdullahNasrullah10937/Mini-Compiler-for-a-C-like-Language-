// =============================================================================
// test_val_io.c  —  VALID test for basic stream input and output (cin/cout)
// =============================================================================

int main() {
    int inputVal = 0;
    float threshold = 5.5;

    // Stream input
    cin >> inputVal;

    // Stream output with conditional check
    if (inputVal > 10) {
        cout << inputVal;
    } else {
        cout << threshold;
    }

    return 0;
}
