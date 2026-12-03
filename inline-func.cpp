#include <iostream>
#include <string>
using namespace std;

// string lenght function
inline int stringLength(string str)
{
    return str.length();
}

// string reverse function
inline string stringReverse(string str)
{
    string reversedStr = str;
    int n = str.length();
    for (int i = 0; i < n / 2; i++)
    {
        swap(reversedStr[i], reversedStr[n - i - 1]);
    }
    return reversedStr;
}

int main()
{
    string str = "HelloWorld!";
    cout << "Length of string: " << stringLength(str) << endl;
    cout << "Reversed string: " << stringReverse(str) << endl;
    cout << "Original string: " << str << endl; // Original string remains unchanged
    return 0;
}