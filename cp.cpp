#include <bits/stdc++.h>
using namespace std;

int main()
{
  vector<long long> v;
  v.reserve(100000000);
  for (long long i = 0; i < 100000000; i++)
  {
      v.push_back(i);
      cout<<i<<endl;
  }
  
  return 0;
}