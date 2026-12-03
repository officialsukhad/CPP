#include <iostream>
using namespace std;

int factorial(int n){
    if(n<=1){
        return 1;
    }
    return (n*factorial(n-1));
}

int fib(int n){
    if(n<=1){
        return 1;
    }
    return fib(n-1)+fib(n-2);
}

int fibi(int n){
    int a=1,b=1,temp=0;
    for (int i = 0; i < n+1; i++)
    {   
        cout<<a<<" ";
        temp=a+b;
        a=b;
        b=temp;
    }
     
}
int fibonacci(int n) {
    if (n <= 1)
        return n;

    int prev = 0, curr = 1;
    for (int i = 2; i <= n; i++) {
        int next = prev + curr;
        prev = curr;
        curr = next;
    }
    return curr;
}


int main(){

    int a=10000000;
    // cout<<"Factorial of "<<a<<" is "<<factorial(a)<<endl;
    // cout<<fib(a)<<endl;
    //

    cout<<fibonacci(a);

    return 0;
}