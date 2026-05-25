// =============================================================================
// test_val_scopes.c  —  VALID test for nested scopes and variable shadowing
// =============================================================================

int main() {
    int x = 10;
    cout << x; // Outer x: 10

    {
        // New scope: shadowing x
        int x = 20;
        int y = 5;
        cout << x; // Shadowed x: 20
        cout << y;

        {
            // Deeper scope: shadowing x and y
            int x = 30;
            int y = 15;
            cout << x; // Deepest shadowed x: 30
            cout << y;
        }

        cout << x; // Back to outer inner x: 20
        cout << y;
    }

    cout << x; // Back to outer x: 10

    return 0;
}
