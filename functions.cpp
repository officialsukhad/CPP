#include <iostream>
using namespace std;

// Function to swap two numbers using reference variables
void swap(int &x, int &y)
{
    int temp;
    temp = x;
    x = y;
    y = temp;
}

// function to swap using pointer refrences
void pswap(int *x, int *y)
{
    int temp;
    temp = *x;
    *x = *y;
    *y = temp;
}

int sum(int x, int y)
{
    return x + y;
}
int sub(int x, int y)
{
    return x - y;
}

int main()
{
    int a = 10, b = 20;
    // cout<<"The Sum of "<<a<<" and "<<b<<" is: "<<sum(a,b)<<endl;
    // cout<<"The Subtraction of "<<a<<" and "<<b<<" is: "<<sub(a,b)<<endl;
    // cout<<"Before Swapping: a= "<<a<<" b= "<<b<<endl;
    // swap(a,b);
    // cout<<"After Swapping: a= "<<a<<" b= "<<b<<endl;

    // pointer query ->> solved!!
    int *p1 = &a;
    int *p2 = &b;
    cout << p1 << endl;
    int sukhad = *p1;
    cout << sukhad << endl;

    return 0;
}
