// Which pieces of a building can be seen from outside? Reads triangles and cameras, draws each view into a small depth buffer the way the game does (backs are not drawn), and tells for every triangle whether a view shows it.
//   gcc -O3 -march=native -ffast-math -o /tmp/unseen unseen.c -lm       stdin: int tris, int cams, float tris[9], float cams[3], float middle[3]; stdout: for each the most dots it has in one view
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define S 720
static float zb[S*S]; static int id[S*S];
int main(void)
{
    int n,c; float mid[3]; if(fread(&n,4,1,stdin)!=1||fread(&c,4,1,stdin)!=1) return 1;
    float *t=malloc(n*36),*k=malloc(c*12); int *seen=calloc(n,4),*now=calloc(n,4); if(fread(t,36,n,stdin)!=n||fread(k,12,c,stdin)!=c||fread(mid,12,1,stdin)!=1) return 1;
    float rad=0; for(int i=0;i<n*3;i++){float d=0;for(int j=0;j<3;j++)d+=(t[i*3+j]-mid[j])*(t[i*3+j]-mid[j]);if(d>rad)rad=d;} rad=sqrtf(rad);
    for(int q=0;q<c;q++){ float *e=k+q*3,f[3],r[3],u[3],l; for(int j=0;j<3;j++)f[j]=mid[j]-e[j]; l=sqrtf(f[0]*f[0]+f[1]*f[1]+f[2]*f[2]); for(int j=0;j<3;j++)f[j]/=l;
        r[0]=f[2];r[1]=0;r[2]=-f[0]; float m=sqrtf(r[0]*r[0]+r[2]*r[2]); r[0]/=m;r[2]/=m; u[0]=f[1]*r[2]-f[2]*r[1];u[1]=f[2]*r[0]-f[0]*r[2];u[2]=f[0]*r[1]-f[1]*r[0];
        float half=l>rad*1.02f?tanf(asinf(rad/l)):2.2f; if(half>2.2f)half=2.2f; float sc=S/2/half; for(int i=0;i<S*S;i++){zb[i]=0;id[i]=-1;}
        for(int i=0;i<n;i++){ float *a=t+i*9,p[3][3],w[3][3]; for(int v=0;v<3;v++)for(int j=0;j<3;j++)w[v][j]=a[v*3+j]-e[j];
            float x1[3],x2[3],g[3]; for(int j=0;j<3;j++){x1[j]=w[1][j]-w[0][j];x2[j]=w[2][j]-w[0][j];} g[0]=x1[1]*x2[2]-x1[2]*x2[1];g[1]=x1[2]*x2[0]-x1[0]*x2[2];g[2]=x1[0]*x2[1]-x1[1]*x2[0];
            if(g[0]*w[0][0]+g[1]*w[0][1]+g[2]*w[0][2]>=0) continue; int bad=0;
            for(int v=0;v<3;v++){ float z=w[v][0]*f[0]+w[v][1]*f[1]+w[v][2]*f[2]; if(z<.3f){bad=1;break;} p[v][0]=S/2+sc*(w[v][0]*r[0]+w[v][1]*r[1]+w[v][2]*r[2])/z; p[v][1]=S/2+sc*(w[v][0]*u[0]+w[v][1]*u[1]+w[v][2]*u[2])/z; p[v][2]=1/z; }
            if(bad){seen[i]=9999;continue;}
            float D=(p[1][0]-p[0][0])*(p[2][1]-p[0][1])-(p[2][0]-p[0][0])*(p[1][1]-p[0][1]); if(fabsf(D)<1e-9f) continue;
            int x0=fmaxf(0,floorf(fminf(p[0][0],fminf(p[1][0],p[2][0])))),X=fminf(S-1,ceilf(fmaxf(p[0][0],fmaxf(p[1][0],p[2][0])))),y0=fmaxf(0,floorf(fminf(p[0][1],fminf(p[1][1],p[2][1])))),Y=fminf(S-1,ceilf(fmaxf(p[0][1],fmaxf(p[1][1],p[2][1]))));
            for(int y=y0;y<=Y;y++)for(int x=x0;x<=X;x++){ float px=x+.5f,py=y+.5f,b1=((px-p[0][0])*(p[2][1]-p[0][1])-(p[2][0]-p[0][0])*(py-p[0][1]))/D,b2=((p[1][0]-p[0][0])*(py-p[0][1])-(px-p[0][0])*(p[1][1]-p[0][1]))/D,b0=1-b1-b2;
                if(b0<0||b1<0||b2<0) continue; float z=b0*p[0][2]+b1*p[1][2]+b2*p[2][2]; if(z>zb[y*S+x]){zb[y*S+x]=z;id[y*S+x]=i;} } }
        memset(now,0,n*4); for(int i=0;i<S*S;i++) if(id[i]>=0) now[id[i]]++; for(int i=0;i<n;i++) if(now[i]>seen[i]) seen[i]=now[i]; }
    fwrite(seen,4,n,stdout); return 0;
}
