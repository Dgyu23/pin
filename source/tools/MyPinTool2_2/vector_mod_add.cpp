#include<iostream>
#include<vector>
using namespace std;
int ModAdd(vector<int>& x1,vector<int>& x2){
    int res = 0;
    for(int i=0;i<4;i++){
        x1[i] = (x1[i] + x2[i]) % 78;
        res += x1[i];
    }
    return res;
}
int main(){
    vector<int> x1 = {247,252,312,828};
    vector<int> x2 = {215,521,114,375};
    vector<int> x3 = {247,252,312,828};
    vector<int> x4 = {215,521,114,375};
    int res1 = 0;
    for(int i=0;i<4;i++){
        x1[i] = (x1[i] + x2[i]) % 78;
        res1 += x1[i];
    }
    int res2 = 0;
    for(int i=0;i<4;i++){
        x3[i] = (x3[i] + x4[i]) % 78;
        res2 += x3[i];
    }
    bool flag = res1 == res2;
    cout << res1 << " " << res2 << " " << flag << endl;
}