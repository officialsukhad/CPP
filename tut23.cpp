#include <iostream>
using namespace std;

class Shop
{
    int itemID[100], itemPRICE[100], counter;

public:
    void initCounter(void) { counter = 0; }
    void setPrice(void);
    void displayPrice(void);
};

void Shop ::setPrice(void)
{
    cout << "Enter The ID of Item " << counter + 1 << " : ";
    cin >> itemID[counter];
    cout << "Enter The Price of Item " << counter + 1 << " : ";
    cin >> itemPRICE[counter];
    counter++;
}

void Shop ::displayPrice(void)
{
    for (int i = 0; i < counter; i++)
    {
        cout << "The Price of ItemID " << itemID[i] << " is " << itemPRICE[i] << endl;
    }
}

int main()
{
    Shop dukaan;
    dukaan.initCounter();
    dukaan.setPrice();
    dukaan.setPrice();
    dukaan.setPrice();
    dukaan.setPrice();
    dukaan.displayPrice();
    return 0;
}