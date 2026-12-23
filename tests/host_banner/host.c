#include <stdio.h>
unsigned char buf[8192]; int n=0;
int mp(int c){ if(n<8192) buf[n++]=(unsigned char)c; return c; }
void mostrar_inicio(void);
int main(void){
    mostrar_inicio();
    printf("BYTES=%d\n",n);
    for(int i=0;i<n;i++) printf("%d ",buf[i]);
    printf("\n");
    return 0;
}
