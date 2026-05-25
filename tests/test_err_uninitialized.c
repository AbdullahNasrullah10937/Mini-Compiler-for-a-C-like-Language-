// Error 9: Use of uninitialized variable (WARNING)
int main() {
    int x;             // declared but NOT initialized
    int y = x + 1;     // WARNING: 'x' used before initialization
    return 0;
}
