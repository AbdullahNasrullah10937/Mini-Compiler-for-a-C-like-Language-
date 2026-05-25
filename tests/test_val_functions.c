// =============================================================================
// test_val_functions.c  —  VALID test for function declarations and calls
// =============================================================================

// Function with multiple parameters
float multiply(float x, float y) {
    return x * y;
}

// Void function with explicit empty return
void logMessage(int code) {
    cout << code;
    return;
}

int main() {
    float a = 2.5;
    float b = 4.0;
    float prod = multiply(a, b);
    
    logMessage(100);
    cout << prod;
    
    return 0;
}
