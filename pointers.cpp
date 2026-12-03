#include <iostream>
using namespace std;

int main()
{
    // what is a pointer ---> data type which holds the address of other data
    int a=3;
    int* b = &a;
    cout<<b<<endl;
    cout<<&a<<endl;
    cout<<*b<<endl;
    // cout<<b<<endl;

    // int** c = &b;
    // cout<<c<<endl;
    // cout<<&b<<endl;
    // cout<<**c<<endl;
    // cout<<*c<<endl;


    return 0;
}
