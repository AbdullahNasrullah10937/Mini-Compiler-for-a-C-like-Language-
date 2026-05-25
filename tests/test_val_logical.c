// =============================================================================
// test_val_logical.c  —  VALID test for logical operators (&&, ||, !)
// =============================================================================

int main() {
    bool hasPermission = true;
    bool isExpired = false;
    int roleLevel = 3;

    // Logical AND, OR, NOT
    bool canAccess = hasPermission && !isExpired;
    bool isSuperuser = (roleLevel > 5) || (roleLevel == 3);

    if (canAccess && isSuperuser) {
        cout << 1;
    } else {
        cout << 0;
    }

    return 0;
}
