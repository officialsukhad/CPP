#include <iostream>
#include <string>
using namespace std;

int main()
{
    int n;
    const int dbsize = 3;
    string database[dbsize] = {"sukhad", "rahul", "ravi"};

    if (!(cin >> n)) return 0;
    string *arr = new string[n];   // dynamic array of strings

    for (int k = 0; k < n; k++)
    {
        string name;
        cin >> name;

        // Check if name exists in database or among previous outputs
        bool exists = false;
        for (int z = 0; z < dbsize; z++) {
            if (name == database[z]) { exists = true; break; }
        }
        if (!exists) {
            for (int p = 0; p < k; p++) {
                if (name == arr[p]) { exists = true; break; }
            }
        }

        if (exists) {
            cout << "OK" << endl;
            arr[k] = name;
        } else {

            int i = 1;
            while (true) {
                string cand = name + to_string(i);

                bool taken = false;
                for (int z = 0; z < dbsize; z++) {
                    if (cand == database[z]) { taken = true; break; }
                }
                if (!taken) {
                    for (int p = 0; p < k; p++) {
                        if (cand == arr[p]) { taken = true; break; }
                    }
                }

                if (!taken) {
                    cout << cand << endl;
                    arr[k] = cand;
                    break;
                }
                ++i;
            }
        }
    }

    delete[] arr;
    return 0;
}
