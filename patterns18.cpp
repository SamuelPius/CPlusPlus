#include <bits/stdc++.h>
using namespace std;

class Solution {
public:
    void printPattern(int n) {
        char a = 'A'+(n-1);
        for(int i=0; i<n; i++) {
            for(char j=(a-i); j<=a; j++) {
                cout<<j<<" ";
            }
            cout<<endl;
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