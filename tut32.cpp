#include <iostream>
using namespace std;

class Complex
{

    int a, b;

public:
    Complex(int, int);
    void printComplex()
    {
        cout << "The Number is " << a << "+" << b << "i" << endl;
    }
};

Complex ::Complex(int x , int y=9)
{
    a = x, b = y;
}


int main()
{
    Complex o1(1, 2), o2(3);
    o1.printComplex();
    o2.printComplex();

    return 0;
}