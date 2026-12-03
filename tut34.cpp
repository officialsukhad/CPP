#include <iostream>
using namespace std;


class Number{
    int a;
    
    public:

        Number(int x=0){
            a=x;
        }
        // if no copy contructor is there compiler auto creates one
        Number(Number &obj){
            cout<<"copy Constructor is called"<<endl;
            a=obj.a;
        }
        void printNumber(){
            cout<<a<<endl;
        }
};
int main()
{
    Number n1,n2(3),n3;
    n1.printNumber();
    n2.printNumber();
    n3.printNumber();

    Number n4(n2);
    n4.printNumber();

    
    return 0;
}