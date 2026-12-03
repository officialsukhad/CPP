#include<iostream>
using namespace std;

int main()
{
    int age;
    cout<<"Tell me your age: "<<endl;
    cin>>age;
    if(age<18)
    {
        cout<<"You Cant come to party";
    }
    else if(age>=18)
    {
        cout<<"You can come to party";
    }
    return 0;
}

