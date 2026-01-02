#include <bits/stdc++.h>
using namespace std;

class Solution {
public:
    void printPattern(int n) {
        for(int i=1; i<=n; i++){
            for(int j=0; j<i; j++){
                cout<<"*";
            }
            for(int j=i; j<n; j++){
                cout<<"  ";
            }
            for(int j=0; j<i; j++){
                cout<<"*";
            }
            cout<<endl;
        }
        for(int i=(n-1); i>0; i--){
            for(int j=0; j<i; j++){
                cout<<"*";
            }
            for(int j=0; j<(n-i); j++){
                cout<<"  ";
            }
            for( int j=0; j<i; j++){
                cout<<"*";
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