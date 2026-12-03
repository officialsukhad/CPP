#include <iostream>
using namespace std;

// ---------- Base Class ----------
class Employee {
public:
    string name;
    int id;

    Employee(string name, int id) {
        this->name = name;
        this->id = id;
    }

    void showDetails() {
        cout << "Name: " << name << endl;
        cout << "ID: " << id << endl;
    }
};

// ---------- Derived Class ----------
class Programmer : public Employee {
public:
    string language;

    // constructor of derived class
    Programmer(string name, int id, string language) 
        : Employee(name, id)   // calling base class constructor
    {
        this->language = language;
    }

    void showProgrammerInfo() {
        // accessing base class method
        showDetails();

        // accessing derived class variable
        cout << "Language: " << language << endl;
    }
};

int main() {
    Programmer p("Sukhad", 101, "C++");
    Employee e("ravi",102);
    e.showDetails();
    p.showProgrammerInfo();
    
    return 0;
}
