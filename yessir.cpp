#include <iostream>
#include <string>
using namespace std;

int main(){
    while (true){
        float a, b;
        cout << "Enter The First No: ";
        cin >> a;
        cout << "Enter The Second No: ";
        cin >> b;

        string x;
        float sol;
        cout << "Enter The Operation[+,-,*,/]: ";
        cin >> x;

        if (x == "+"){
            sol = (a + b);
        }
        else if (x == "-"){
            sol = (a - b);
        }
        else if (x == "*"){
            sol = (a * b);
        }
        else if (x == "/"){
            if (b == 0){
                cout << "Undefined" << endl;
            }
            else{
                sol = (a / b);
            }
        }
        else{
            cout << "Invalid Operation or Number!!" << endl;
        }

        cout << "Result: " << sol << endl;
    }
    return 0;
}