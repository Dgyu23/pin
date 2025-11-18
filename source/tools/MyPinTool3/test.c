#include <stdio.h>
int x = 10; 
int y = 11; 
int main(){
    int z = 12; 
    for (int i = 0;i < 10;i++){
        z *= x * y;
    }   
    printf("z=%d\n", z);
    return 0;
}
