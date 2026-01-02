#include <bits/stdc++.h>
using namespace std;

class Solution {
public:
    void printPattern(int n) {
        char count = 'A';
        for(int i = 0; i < n; i++) {
            //char count = 'A';
            for(int j = 0; j <= i; j++) {
                cout << count;
            }
            count++;
            cout << endl;
        }
    }
};

int main() {
    int n;
    cout<<"Please enter the value of integer N:"<<endl;
    cin>>n;
    Solution patts;
    patts.printPattern(n);
    return 0;
}