// #include <iostream>
// using namespace std;

// class Complex{

//     int a,b;

//     public:
//         Complex(int,int);

//         void printComplex(){
//             cout<<"The Number is "<<a<<"+"<<b<<"i"<<endl;
//         }
// };

// Complex :: Complex(int x = 0,int y = 0){
//     a=x,b=y;
// }

// int main()
// {
//     Complex o1(1,2),o2(3,4),o3;
//     o1.printComplex();
//     o2.printComplex();
//     o3.printComplex();

//     return 0;
// }

#include <iostream>
#include <math.h>
using namespace std;

class Point
{
    int x, y;

public:
    Point(int a, int b)
    {
        x = a,
        y = b;
    }
    friend void distance(Point o1, Point o2);
    void DisplayPoint(void)
    {
        cout << "the point is (" << x << " ," << y << ")" << endl;
    }
};

void distance(Point o1, Point o2)
{
    float distance = sqrt(pow((o2.x - o1.x), 2) + pow((o2.y - o1.y), 2));
    cout << "The Distance is " << distance;
}

int main()
{
    Point p(1, 2);
    p.DisplayPoint();
    Point q(1, 4);
    q.DisplayPoint();
    distance(p, q);
    return 0;
}