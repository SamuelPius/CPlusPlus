#include <bits/stdc++.h>
using namespace std;

class Solution {
public:
    void printPattern(int n) {
        int inc=0;
        for(int i=n; i>0; i--) {
            for(int j=1; j<i; j++) {
                cout<<" ";
            }
            inc++;
            char count = 'A';
            for(int k=0; k<inc; k++) {
                cout<<count++;
            }
            if(i<n) {
                count--;
                for(int l=1; l<inc; l++) {
                    cout<<--count;
                }
                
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