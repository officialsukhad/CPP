#include <bits/stdc++.h>
using namespace std;

int main()
{
    int n;
    cin >> n;
    vector<string>v;

    for( int i = 1 ; i <= n ; i++)
    {
        string s;
        cin >> s;
        int count = 0;
        int ct = 1;

        for(int j = 0 ; j < v.size() ; j++)
        {
            if(v[j]!=s){
                count = count + 1;
            }
            if(v[j]==s){
                s = s + to_string(ct);
                ct++;
            }
        }
        if(count == v.size()){
            v.push_back("OK");
        }
        else{
            v.push_back(s);
        }
        for( int j = 0; j < v.size() ; j++){
            cout << v[j] << endl;
        }
    }
}
