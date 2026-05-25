// Error 1: Undeclared variable
int main() {
    int x = 10;
    int y = x + z;     // ERROR: 'z' was never declared
    return y;
}
