#include <iostream>
using namespace std;

class Complex
{

    int a, b;

public:
    Complex(int, int);
    Complex(void);
    Complex(int);

    void printComplex()
    {
        cout << "The Number is " << a << "+" << b << "i" << endl;
    }
};

Complex ::Complex(int x , int y)
{
    a = x, b = y;
}
Complex ::Complex(int x)
{
    a = x, b = 0;
}
Complex ::Complex()
{
    a = b = 0;
}

int main()
{
    Complex o1(1, 2), o2(3),o3;
    o1.printComplex();
    o2.printComplex();
    o3.printComplex();

    return 0;
}