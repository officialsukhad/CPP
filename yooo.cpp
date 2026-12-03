#include <iostream>
#include <string>
using namespace std;

string reverseString(string str)
{
    int strLen = str.length();
    string reversedString;
    for (int i = 0; i < strLen / 2; i++)
    {
        swap(str[i], str[strLen - i - 1]);
    }
    return str;
}

int main()
{
    string name = "Hello World";
    cout << "Original String: " << name << endl
         << "Reversed String: " << reverseString(name);

    return 0;
}