#include <bits/stdc++.h>
using namespace std;


void  printVec(vector<int> &vec){
    for (int i:vec)
    {
        cout<<i<<endl;
    }
    
}
int main()
{
    vector<int> v;
    for (int i = 0; i < 4; i++)
    {
        cin>>v[i];
    }
    cout<<"before swapping"<<endl;
    printVec(v);
    sort(v.begin(),v.end());
    cout<<"after swapping"<<endl;
    printVec(v);

    
    return 0;
}