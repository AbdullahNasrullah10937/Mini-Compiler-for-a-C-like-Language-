// Error 2: Type mismatch in initialization
int main() {
    int  a = 3.14;     // ERROR: float literal cannot initialize int
    bool b = 42;       // ERROR: int cannot initialize bool
    return 0;
}
