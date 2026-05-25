// Error 10: Modulo on float operands
int main() {
    float a = 5.0;
    float b = 2.0;
    float c = a % b;   // ERROR: '%' operator is not valid for float operands
    return 0;
}
