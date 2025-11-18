#include<iostream>
#include<vector>
using namespace std;
int ModMult(vector<int>& x1,vector<int>& x2){
    int res = 0;
    for(int i=0;i<16;i++){
        x1[i] = (x1[i] * x2[i]) % 79;
        res += x1[i];
    }
    return res;
}
int main(){
    vector<int> x1 = {247,252,312,828,437,63,841,977,58,279,241,411,938,281,944,951};
    vector<int> x2 = {215,521,114,375,475,147,3,868,227,42,975,826,489,773,240,317};
    vector<int> x3 = {247,252,312,828,437,63,841,977,58,279,241,411,938,281,944,951};
    vector<int> x4 = {215,521,114,375,475,147,3,868,227,42,975,826,489,773,240,317};
    // ModMult
    int res1 = ModMult(x1,x2);
    int res2 = ModMult(x3,x4);
    bool flag = res1 == res2;
    cout << res1 << " " << res2 << " " << flag << endl;
}