#include <iostream>
#include <string>
using namespace std;

int main()
{
    int n;
    string database[] = {"sukhad","rahul","ravi"};
    string nam;
    int found;
    cin>>n;
    string arr[n];
    for (int j = 0; j < n; j++)
    {
        cin>>arr[j];
    }
    for (int k = 0; k < n; k++)
    {
        if (arr[k] == database[k])
        {
            cout<<"OK";
            found = 1;
        }
        else
        
    }

    
    
    if (found != 1)
    {
        
        nam = nam+"1";
        arr->append(nam);
        cout<<nam;
    }
    
    
    return 0;
}