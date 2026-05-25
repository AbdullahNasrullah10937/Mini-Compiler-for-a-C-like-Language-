// Error 3: Redeclaration in same scope
int main() {
    int x = 5;
    int x = 10;        // ERROR: 'x' already declared in this scope
    return 0;
}
