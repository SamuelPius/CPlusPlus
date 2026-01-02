#include <bits/stdc++.h>
using namespace std;

class Solution {
public:
    void printPattern(int n) {
        for(int i=0;i<n;i++){
            cout<<"*";
        }
        cout<<endl;
        for(int i=0; i<(n-2); i++){
            cout<<"*";
            for(int j=0;j<(n-2);j++){
                cout<<" ";
            }
            cout<<"*";
            cout<<endl;
        }
        if(n>1){
            for(int i=0;i<n;i++){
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