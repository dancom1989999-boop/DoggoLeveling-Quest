#include <stdio.h>
#include "vec.h"
#include "floor.inc"
int c_read(const unsigned char *r,int n){return fl_read(r,n);}
int c_way(float *a,float *b,int may,float *o,int most,int *whole){return fl_way(*(V3*)a,*(V3*)b,may,(V3*)o,most,whole);}
int c_find(float *p,float r,int may,float *o){return fl_find(*(V3*)p,r,may,(V3*)o);}
int c_legs(void){return fl_legs;}
void c_open(float *a,float *b,int on){fl_open(*(V3*)a,*(V3*)b,on);}
int c_kind(int i){return fl.s[i].kind;} int c_to(int i,int e){return fl.s[i].to[e];} int c_n(void){return fl.sn;}
