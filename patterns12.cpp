#include <bits/stdc++.h>
using namespace std;

int main() {
    int n;
    cout<<"Please enter the value of integer N:"<<endl;
    cin>>n;
    for(int i=0; i<=n; i++){
        for(int j=1; j<=i; j++){
            cout<<j;
        }
        for(int l=0;l<2*(n-i); l++){
            cout<<" ";
        }
        for (int k=i; k>0; k--){
            cout<<k;
        }
        cout<<endl;
    }
    return 0;
}