#include <bits/stdc++.h>
using namespace std;

int main() {
    int n;
    cout<<"Please enter the value of integer N:"<<endl;
    cin>>n;
    int count=1;
    for(int i=0; i<=n; i++){
        for(int j=1; j<=i; j++){
            cout<<count++<<" ";
        }
        cout<<endl;
    }
    return 0;
}