#include <iostream>
#include <string>
using namespace std;

class Employee
{
// public declaration
public:
    string name;
    int age;
    int salary;
    // constructor
    Employee(string str, int a, int s)
    {
        this->name = str;
        this->age = a;
        this->salary = s;
        
    }
    // methods
    void printDetail()
    {
        cout << "The name of employee is " << this->name << " and the age of the employee is " << this->age << " and the salary is " << this->salary << endl<<"and secret key is "<<secretkey;
    }
     
// private declaration
private:
    int secretkey = 696916969;
};

int main()
{
    Employee sukhad("sukhad", 18, 123456);
    // sukhad.name = "Sukhad";
    // sukhad.age = 18;
    // sukhad.salary = 1234567899;

    sukhad.printDetail();
    // cout<<sukhad.secrectkey;
    return 0;
}