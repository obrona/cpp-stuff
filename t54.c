#include <stdio.h>  

int store[1000];

int fib(int n) {
    if (n <= 1) return n;
    if (store[n] != 0) return store[n];
    return store[n] = fib(n - 1) + fib(n - 2);
}

int main(void) {
    printf("Hello, world!\n");
    printf("%d\n", fib(40));
    return 0;    
}