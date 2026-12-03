#include <iostream>
using namespace std;

int main()
{
    float marks1, marks2, marks3;
    cout << "Enter Marks1: " << endl;
    cin >> marks1;
    cout << "Enter Marks2: " << endl;
    cin >> marks2;
    cout << "Enter Marks3: " << endl;
    cin >> marks3;

    if (((marks1 + marks2 + marks3) / 300) * 100 >= 40)
    {
        if (marks1 >= 33 && marks2 >= 33 && marks3 >= 33)
        {
            cout << "You Passed by subject and total";
        }
        else
        {
            cout << "You Failed in one of the subject";
        }
    }
    else
    {
        cout << "You Failed by total %age";
    }

    return 0;
}