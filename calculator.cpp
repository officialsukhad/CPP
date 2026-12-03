#include <iostream>
using namespace std;

int main() {
    int n1, n2;
    char op; // store operator as char
    cout << "Enter 1st Number: ";
    cin >> n1;
    cout << "Enter 2nd Number: ";
    cin >> n2;
    cout << "Enter Operator [+,-,*,/]: ";
    cin >> op;

    float sol;

    // Use if-else or switch-case to perform operation
    if(op == '+') {
        sol = n1 + n2;
    } else if(op == '-') {
        sol = n1 - n2;
    } else if(op == '*') {
        sol = n1 * n2;
    } else if(op == '/') {
        if(n2 != 0) {
            sol = (float)n1 / n2;
        } else {
            cout << "Cannot divide by zero!" << endl;
            return 1;
        }
    } else {
        cout << "Invalid operator!" << endl;
        return 1;
    }

    cout << "Result: " << sol << endl;
    return 0;
}
