#include <iostream>
using namespace std;

int count=0;

class num{
    public:
        num(void){
            cout<<"Entered in Constructor"<<endl;
            count++;
            cout<<"object is created . Object no: "<<count<<endl;
        }
        ~num(){
            cout<<"Entered in destructor"<<endl;
            cout<<"object is removed . Object no: "<<count<<endl;
            count--;
        }


};
int main()
{
    cout<<"entering Main block"<<endl;
    cout<<"Object a1 is created"<<endl;
    num a1;
    {
        cout<<"Enetering Block"<<endl;
        cout<<"2 Object created"<<endl;
        num a2,a3;
        cout<<"Exiting Block"<<endl;
        
    }
    cout<<"exiting Main block"<<endl;

    
    return 0;
}