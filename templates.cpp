#include <bits/stdc++.h>
using namespace std;

template <class T>
class Vector
{
public:
    T *arr;
    int size;
    Vector(int m)
    {
        size = m;
        arr = new T[size];
    }
    int dotProduct(Vector &v)
    {
        T d = 0;
        for (int i = 0; i < size; i++)
        {
            d += this->arr[i] * v.arr[i];
        }
        return d;
    }
};

int main()
{
    Vector<int> v1(3);
    v1.arr[0] = 9;
    v1.arr[1] = 2;
    v1.arr[2] = 4;

    Vector<int> v2(3);
    v2.arr[0] = 0;
    v2.arr[1] = 1;
    v2.arr[2] = 2;

    int a = v1.dotProduct(v2);
    cout << a << endl;

    Vector<float> v3(3);
    v3.arr[0] = 9.12;
    v3.arr[1] = 2.65;
    v3.arr[2] = 4.98;

    Vector<float> v4(3);
    v4.arr[0] = 0.13;
    v4.arr[1] = 1.876;
    v4.arr[2] = 2.94;

    float b = v3.dotProduct(v4);
    cout << b << endl;

    return 0;
}