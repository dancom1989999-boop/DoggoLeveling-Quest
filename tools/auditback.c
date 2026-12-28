// gcc -O3 -march=native -o back back.c -lm : for each triangle: from how many places its BACK is the nearest thing you see, and the most pixels of it. stdin: tn, cn, triangles 9f, cameras 3f. stdout: tn times {int pixels, int cams, float cam[3]}
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#define W 96
int main(){int tn,cn;fread(&tn,4,1,stdin);fread(&cn,4,1,stdin);float*T=malloc(tn*36+4),*C=malloc(cn*12+4);fread(T,36,tn,stdin);fread(C,12,cn,stdin);
 struct{int px,cams;float at[3];}*o=calloc(tn+1,sizeof *o);int*cnt=calloc(tn+1,4);static float z[W*W];static int id[W*W];
 for(int c=0;c<cn;c++){float*q=C+c*3;int touched=0;static int list[6*W*W];
  for(int f=0;f<6;f++){int a=f/2,b=(a+1)%3,e=(a+2)%3;float s=f&1?-1:1;for(int i=0;i<W*W;i++){z[i]=0;id[i]=0;}
   for(int i=0;i<tn;i++){float p[3][3],*t=T+i*9;int in=0;for(int k=0;k<3;k++){p[k][0]=t[k*3+b]-q[b];p[k][1]=t[k*3+e]-q[e];p[k][2]=(t[k*3+a]-q[a])*s;in+=p[k][2]>.02;}if(!in)continue;
    float P[4][3];int m=0;for(int k=0;k<3;k++){float*A=p[k],*B=p[(k+1)%3];int x=A[2]>.02,y=B[2]>.02;if(x){memcpy(P[m++],A,12);}if(x!=y){float g=(.02-A[2])/(B[2]-A[2]);for(int j=0;j<3;j++)P[m][j]=A[j]+(B[j]-A[j])*g;m++;}}
    // front or back: normal against the way to the camera
    float u[3],v[3],n[3];for(int k=0;k<3;k++){u[k]=t[3+k]-t[k];v[k]=t[6+k]-t[k];}n[0]=u[1]*v[2]-u[2]*v[1];n[1]=u[2]*v[0]-u[0]*v[2];n[2]=u[0]*v[1]-u[1]*v[0];float d=0;for(int k=0;k<3;k++)d+=n[k]*(q[k]-t[k]);int mark=d<0?-(i+1):i+1;
    for(int g=1;g+1<m;g++){float X[3],Y[3],Z[3];float*V[3]={P[0],P[g],P[g+1]};for(int k=0;k<3;k++){Z[k]=1/V[k][2];X[k]=(V[k][0]*Z[k]+1)*W/2;Y[k]=(V[k][1]*Z[k]+1)*W/2;}
     double D=(Y[1]-Y[2])*(X[0]-X[2])+(X[2]-X[1])*(Y[0]-Y[2]);if(fabsf(D)<1e-7)continue;int x0=fmaxf(0,floorf(fminf(X[0],fminf(X[1],X[2])))),x1=fminf(W-1,ceilf(fmaxf(X[0],fmaxf(X[1],X[2])))),y0=fmaxf(0,floorf(fminf(Y[0],fminf(Y[1],Y[2])))),y1=fminf(W-1,ceilf(fmaxf(Y[0],fmaxf(Y[1],Y[2]))));
     for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){double A=((Y[1]-Y[2])*(x+.5f-X[2])+(X[2]-X[1])*(y+.5f-Y[2]))/D,B=((Y[2]-Y[0])*(x+.5f-X[2])+(X[0]-X[2])*(y+.5f-Y[2]))/D,G=1-A-B;if(A<0||B<0||G<0)continue;float w=A*Z[0]+B*Z[1]+G*Z[2];int j=y*W+x;
       if(mark>0?w>=z[j]*(id[j]<0?.985f:1):w>z[j]*1.015f){z[j]=w;id[j]=mark;}}}}       // of a front and a back in the same place the front counts
   for(int i=0;i<W*W;i++)if(id[i]<0){int k=-id[i]-1;if(!cnt[k]++)list[touched++]=k;}}
  for(int i=0;i<touched;i++){int k=list[i];if(cnt[k]>1)o[k].cams++;if(cnt[k]>o[k].px){o[k].px=cnt[k];memcpy(o[k].at,q,12);}cnt[k]=0;}}
 fwrite(o,sizeof *o,tn,stdout);return 0;}
