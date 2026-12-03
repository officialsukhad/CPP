#include <iostream>
using namespace std;
int main()
{
    int a = 5;
    int* ptr = &a;
    int** ptr2 = &ptr;
    int*** ptr3 = &ptr2;
    cout<<***ptr3<<" : "<<a;
    return 0;
}