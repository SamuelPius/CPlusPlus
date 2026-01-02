#include <bits/stdc++.h>
using namespace std;

class Solution {
public:
    void printPattern(int n) {
        for(int i = n; i > 0; i--) {
            char count = 'A';
            for(int j = 0; j < i; j++) {
                cout << count++;
            }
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