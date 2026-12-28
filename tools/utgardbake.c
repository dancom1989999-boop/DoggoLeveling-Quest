// Paints our own stone and wood into the picture places (UVs) of a mesh: every dot asks where it is in the world and which way it looks.
//   gcc -O3 -march=native -ffast-math -fopenmp utgardbake.c -o utgardbake -lm ; called by utgardtex.py:  utgardbake <in> <out>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
typedef struct{float x,y,z;}V;
typedef struct{V p[3],n[3];float uv[3][2];int mat,cyl,first,count,id;float T[3],B[3],R,cx,cz,area;}Tri;    // T,B: along and up in the surface; cyl: around cx,cz with radius R
typedef struct{V a,b;int kind;}Edge;                                                                       // 1 outer edge, 2 inner corner, 4 corner stones, 8 arch stones, 16 top edge (water runs down from it)
enum{BLOCK,FLAGS,PLANK,BEAM,SLAB,ROOF};
static inline V sub(V a,V b){return(V){a.x-b.x,a.y-b.y,a.z-b.z};}
static inline V add(V a,V b,float k){return(V){a.x+b.x*k,a.y+b.y*k,a.z+b.z*k};}
static inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline V crs(V a,V b){return(V){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static inline V nrm(V a){float l=sqrtf(dot(a,a))+1e-12f;return(V){a.x/l,a.y/l,a.z/l};}
static inline float cl(float x){return x<0?0:x>1?1:x;}
static inline float sm(float x){x=cl(x);return x*x*(3-2*x);}
static inline float mx(float a,float b,float k){return a+(b-a)*k;}
static inline uint32_t hs(int a,int b,int c){uint32_t h=a*374761393u+b*668265263u+c*2147483647u;h=(h^(h>>13))*1274126177u;h^=h>>16;h*=2246822519u;return h^(h>>13);}
static inline float rnd(int a,int b,int c){return(hs(a,b,c)&0xffffff)/16777216.f;}
static float vn(float x,float y,float z,int s){int X=floorf(x),Y=floorf(y),Z=floorf(z);float fx=x-X,fy=y-Y,fz=z-Z,r=0;fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy);fz=fz*fz*(3-2*fz);
 for(int k=0;k<2;k++)for(int j=0;j<2;j++)for(int i=0;i<2;i++)r+=(i?fx:1-fx)*(j?fy:1-fy)*(k?fz:1-fz)*rnd(X+i,Y+j,(Z+k)*7919+s);return r*2-1;}
static float PX;                                                                                            // metres of one dot: nothing finer is drawn
static float fb(V p,float f,int oct,int s){float a=1,r=0,t=0;for(int o=0;o<oct;o++){if(f*PX>.5f&&o)break;r+=a*vn(p.x*f,p.y*f,p.z*f,s+o*31);t+=a;a*=.55f;f*=2.03f;}return r/t*1.6f;}
// ---- what is in the way of the light ----
typedef struct{V lo,hi;int l,r,n;}Bx;static Bx*bv;static int nb;static V(*wt)[3];static int*ord;static int wn;
static int axis;static int cmp(const void*a,const void*b){V*p=wt[*(int*)a],*q=wt[*(int*)b];float x=((float*)&p[0])[axis]+((float*)&p[1])[axis]+((float*)&p[2])[axis],y=((float*)&q[0])[axis]+((float*)&q[1])[axis]+((float*)&q[2])[axis];return x<y?-1:x>y;}
static int build(int a,int n){int m=nb++;V lo={1e9,1e9,1e9},hi={-1e9,-1e9,-1e9};for(int i=a;i<a+n;i++)for(int k=0;k<3;k++){V p=wt[ord[i]][k];lo.x=fminf(lo.x,p.x);lo.y=fminf(lo.y,p.y);lo.z=fminf(lo.z,p.z);hi.x=fmaxf(hi.x,p.x);hi.y=fmaxf(hi.y,p.y);hi.z=fmaxf(hi.z,p.z);}
 bv[m].lo=lo;bv[m].hi=hi;if(n<=4){bv[m].l=a;bv[m].n=n;return m;}bv[m].n=0;V d=sub(hi,lo);axis=d.x>d.y&&d.x>d.z?0:d.y>d.z?1:2;qsort(ord+a,n,4,cmp);int l=build(a,n/2),r=build(a+n/2,n-n/2);bv[m].l=l;bv[m].r=r;return m;}
static float hit(V o,V d,float far){int st[64],sp=0;st[sp++]=0;V iv={1/(fabsf(d.x)<1e-9f?1e-9f:d.x),1/(fabsf(d.y)<1e-9f?1e-9f:d.y),1/(fabsf(d.z)<1e-9f?1e-9f:d.z)};
 while(sp){Bx*b=&bv[st[--sp]];float x0=(b->lo.x-o.x)*iv.x,x1=(b->hi.x-o.x)*iv.x,y0=(b->lo.y-o.y)*iv.y,y1=(b->hi.y-o.y)*iv.y,z0=(b->lo.z-o.z)*iv.z,z1=(b->hi.z-o.z)*iv.z;float a=fmaxf(fmaxf(fminf(x0,x1),fminf(y0,y1)),fmaxf(fminf(z0,z1),0)),e=fminf(fminf(fmaxf(x0,x1),fmaxf(y0,y1)),fminf(fmaxf(z0,z1),far));if(a>e)continue;
  if(!b->n){st[sp++]=b->l;st[sp++]=b->r;continue;}
  for(int i=0;i<b->n;i++){V*p=wt[ord[b->l+i]],e1=sub(p[1],p[0]),e2=sub(p[2],p[0]),h=crs(d,e2);float q=dot(e1,h);if(fabsf(q)<1e-9f)continue;float f=1/q;V s=sub(o,p[0]);float u=f*dot(s,h);if(u<0||u>1)continue;V g=crs(s,e1);float v=f*dot(d,g);if(v<0||u+v>1)continue;float t=f*dot(e2,g);if(t>1e-3f&&t<far)far=t;}}
 return far;}
// ---- the patterns; every one gives a height, a shade number for the piece and how far it is to its edge ----
typedef struct{float h,d;uint32_t id;float along;}P;
static const float ROW[6]={.56f,.68f,.60f,.74f,.52f,.66f};                                                // rows of blocks, level all over the castle: 3.76 m and again
static int row(float v,float*lo,float*hi){float pack=floorf(v/3.76f),q=v-pack*3.76f,a=0;int i=0;while(i<5&&q>=a+ROW[i])a+=ROW[i++];*lo=q-a;*hi=a+ROW[i]-q;return(int)pack*6+i;}
static P blocks(float u,float v,float w,int around,int seed,float quoin,float ax,float ad,int aid,V p){
 float jag=.012f*vn(p.x*7,p.y*7,p.z*7,5)+.006f*vn(p.x*19,p.y*19,p.z*19,6);P r;float lo,hi;int R=row(v+.02f*vn(p.x*.3f,p.y*.3f,p.z*.3f,9),&lo,&hi);float dv=fminf(lo,hi);
 if(ad<.44f){int k=(int)floorf(ax);float f=ax-k;r.d=fminf(fminf(f,1-f)*.42f,fminf(ad+.03f,.44f-ad));r.id=hs(aid,k,77);r.d+=jag;goto end;}       // stones standing around an arch
 float q=(R&1)?.36f:.62f;if(quoin<q){r.d=fminf(dv,q-quoin);r.id=hs(R,aid,31);r.d+=jag;goto end;}
 {float x=u/w+rnd(R,seed,3);int k=floorf(x);
#define EDGE(K) ((K)+(rnd(R,around?(((K)%around)+around)%around:(K),seed+11)-.5f)*.52f)
 if(x<EDGE(k))k--;else if(x>=EDGE(k+1))k++;float a=(x-EDGE(k))*w,b=(EDGE(k+1)-x)*w;int kk=around?((k%around)+around)%around:k;r.id=hs(R,kk,seed+17);float du=fminf(a,b);
 float s=rnd(r.id,1,1);if(s<.10f&&a+b>.9f){float m=(a+b)*.5f-a;du=fminf(du,fabsf(m));r.id+=m>0?0:991;}                               // a few blocks are really two small ones, or two flat ones
 else if(s>.93f){float m=(lo+hi)*.5f-lo;dv=fminf(dv,fabsf(m));r.id+=m>0?0:577;}
 r.d=fminf(du,dv);float c=.10f*rnd(r.id,2,5);if(du<c&&dv<c)r.d=c-hypotf(c-du,c-dv);r.d+=jag;}
 end:r.h=sm(r.d/.055f);r.along=0;return r;}
static P flags(float u,float v,int seed,V p){return blocks(u,v*.72f,1.05f,0,seed+100,9,0,9,0,p);}
static P planks(float u,float v,float bw,float len,int seed,V p){P r;float x=v/bw;int k=floorf(x);float f=x-k;float s=u/len+rnd(k,seed,3);int j=floorf(s);float g=s-j;r.id=hs(k,j,seed);r.along=g*len;float gap=fminf(f,1-f)*bw,e=fminf(g,1-g)*len;r.d=fminf(gap,e);r.h=sm(r.d/.016f)*(1-.25f*(2*f-1)*(2*f-1));return r;}
static float grain(float u,float v,float off,V p){(void)p;return .6f*vn(u*1.3f+off,v*26,off*3,41)+.4f*vn(u*3.1f+off*2,v*70*(PX<.012f?1:.4f),off,43)+.5f*vn(u*.7f,v*7+1.2f*vn(u*.8f,v*2,off,44),off*5,45);}
typedef struct{V p,n;float u,v,wear,inner,quoin,top,ax,ad;int aid;const Tri*t;}At;
static float heightAt(const At*a,float du,float dv,P*o){const Tri*t=a->t;V T={t->T[0],t->T[1],t->T[2]},B={t->B[0],t->B[1],t->B[2]};V p=add(add(a->p,T,du),B,dv);float u=a->u+du,v=a->v+dv;P r;
 switch(t->mat){
 case BLOCK:r=blocks(u,v,t->cyl?6.2831853f*t->R/t->cyl:1.18f,t->cyl,t->cyl?7:t->id&63,a->quoin,a->ax,a->ad,a->aid,p);r.h+=.16f*fb(p,3.1f,4,51)*r.h+.10f*fb(p,17,3,52);{float pit=vn(p.x*11,p.y*11,p.z*11,53);r.h-=.30f*sm((pit-.52f)/.3f);}r.h+=(rnd(r.id,4,4)-.5f)*.25f;break;
 case FLAGS:r=flags(u,v,t->id&63,p);r.h+=.12f*fb(p,2.3f,4,54)+.06f*fb(p,15,3,55);r.h+=(rnd(r.id,4,4)-.5f)*.18f;break;
 case SLAB:r.d=1;r.id=hs(t->id,5,5);r.along=0;r.h=.8f+.16f*fb(p,3.7f,4,56)+.08f*fb(p,17,3,57);break;
 case PLANK:case ROOF:r=planks(u,v,t->mat==ROOF?.34f:.29f,t->mat==ROOF?3.7f:4.6f,t->id&63,p);r.h+=.10f*grain(u,v,(r.id&255)*.37f,p);break;
 default:r.d=1;r.id=hs(t->id,9,9);r.along=1;{float g=grain(u,v,(r.id&255)*.37f,p),c=vn(u*.55f,v*9,(r.id&255)*.7f,58);r.h=.9f+.10f*g-.55f*sm((.06f-fabsf(c))/.06f)*sm(vn(u*.5f,v*2,r.id&255,59)*2+.3f);}}
 *o=r;return r.h;}
static void col(float*c,uint32_t h,float k){c[0]=mx(c[0],h>>16&255,k);c[1]=mx(c[1],h>>8&255,k);c[2]=mx(c[2],h&255,k);}
int main(int argc,char**argv){(void)argc;FILE*f=fopen(argv[1],"rb");int N,L,tn,en,ln,rays;float px;V lamp[8],lc[8];
#define RD(x,n) if(fread(x,4,n,f)!=(size_t)(n))return 1
 RD(&N,1);RD(&L,1);RD(&rays,1);RD(&px,1);PX=px;RD(&ln,1);RD(lamp,3*ln);RD(lc,3*ln);RD(&tn,1);Tri*t=malloc(sizeof(Tri)*tn);RD(t,sizeof(Tri)/4*tn);RD(&en,1);Edge*ed=malloc(sizeof(Edge)*(en+1));RD(ed,sizeof(Edge)/4*en);
 RD(&wn,1);wt=malloc(36*wn);RD(wt,9*wn);fclose(f);ord=malloc(4*wn);for(int i=0;i<wn;i++)ord[i]=i;bv=malloc(sizeof(Bx)*(2*wn+2));build(0,wn);
 // which triangle is under every dot
 int*who[2];int size[2]={N,L};for(int g=0;g<2;g++){int n=size[g];int*w=who[g]=malloc(4L*n*n);for(long i=0;i<(long)n*n;i++)w[i]=-1;
  for(int pass=0;pass<2;pass++)for(int i=0;i<tn;i++){float x[3],y[3];for(int k=0;k<3;k++){x[k]=t[i].uv[k][0]*n-.5f;y[k]=(1-t[i].uv[k][1])*n-.5f;}float d=(y[1]-y[2])*(x[0]-x[2])+(x[2]-x[1])*(y[0]-y[2]);if(fabsf(d)<1e-9f)continue;
   float m[3];for(int k=0;k<3;k++){int a=(k+1)%3,b=(k+2)%3;m[k]=pass?-(.75f*hypotf(x[a]-x[b],y[a]-y[b])/fabsf(d)):-1e-5f;}                  // second time: also the dots that are only touched
   int x0=fmaxf(0,floorf(fminf(x[0],fminf(x[1],x[2])))-1),x1=fminf(n-1,ceilf(fmaxf(x[0],fmaxf(x[1],x[2])))+1),y0=fmaxf(0,floorf(fminf(y[0],fminf(y[1],y[2])))-1),y1=fminf(n-1,ceilf(fmaxf(y[0],fmaxf(y[1],y[2])))+1);
   for(int Y=y0;Y<=y1;Y++)for(int X=x0;X<=x1;X++){float A=((y[1]-y[2])*(X-x[2])+(x[2]-x[1])*(Y-y[2]))/d,B=((y[2]-y[0])*(X-x[2])+(x[0]-x[2])*(Y-y[2]))/d,C=1-A-B;if(A<m[0]||B<m[1]||C<m[2])continue;long j=(long)Y*n+X;if(w[j]<0)w[j]=i;}}}
#define AT(g,X,Y,i,A,B,C) float A,B,C;{int n=size[g];const Tri*q=&t[i];float x[3],y[3];for(int k=0;k<3;k++){x[k]=q->uv[k][0]*n-.5f;y[k]=(1-q->uv[k][1])*n-.5f;}float d=(y[1]-y[2])*(x[0]-x[2])+(x[2]-x[1])*(y[0]-y[2]);A=((y[1]-y[2])*(X-x[2])+(x[2]-x[1])*(Y-y[2]))/d;B=((y[2]-y[0])*(X-x[2])+(x[0]-x[2])*(Y-y[2]))/d;C=1-A-B;}
#define MIX(q,a,b,c) add(add((V){0,0,0},q[0],a),add(add((V){0,0,0},q[1],b),q[2],c),1)
 // light: how much open sky, how close things are, and the lamps
 float(*li)[5]=calloc((long)L*L,20),(*lb)[5]=calloc((long)L*L,20);
#pragma omp parallel for schedule(dynamic,8)
 for(int Y=0;Y<L;Y++)for(int X=0;X<L;X++){long j=(long)Y*L+X;int i=who[1][j];if(i<0)continue;AT(1,X,Y,i,A,B,C);V p=MIX(t[i].p,A,B,C),n=nrm(crs(sub(t[i].p[1],t[i].p[0]),sub(t[i].p[2],t[i].p[0])));V sn=nrm(MIX(t[i].n,A,B,C));if(dot(n,sn)<0)n=(V){-n.x,-n.y,-n.z};
  V o=add(p,n,.03f),a=nrm(crs(n,fabsf(n.y)<.9f?(V){0,1,0}:(V){1,0,0})),b=crs(n,a);float sky=0,near=0,rot=rnd(X,Y,3),r2=rnd(X,Y,4);
  for(int k=0;k<rays;k++){float u=(k+r2)/rays,ph=6.2831853f*(k*.61803399f+rot),s=sqrtf(u),c=sqrtf(1-u);V d={a.x*cosf(ph)*s+b.x*sinf(ph)*s+n.x*c,a.y*cosf(ph)*s+b.y*sinf(ph)*s+n.y*c,a.z*cosf(ph)*s+b.z*sinf(ph)*s+n.z*c};float g=d.y<-1e-3f?(o.y+.1f)/-d.y:1e9f;if(g<0)g=.01f;float h=hit(o,d,90);
   near+=1-expf(-fminf(h,g)/1.1f);if(h<90&&h<g){sky+=.10f;continue;}sky+=d.y<0?.30f*fminf(1,.3f+g/6):.62f+.5f*d.y+.16f*fmaxf(0,d.x*.55f+d.y*.5f-d.z*.67f);}
  li[j][0]=sky/rays;li[j][1]=near/rays;for(int q=0;q<ln;q++)for(int s=0;s<6;s++){V to=add(lamp[q],(V){rnd(X,s,1+Y)-.5f,rnd(X,s,2+Y)-.5f,rnd(X,s,3+Y)-.5f},.5f);V d=sub(to,o);float D=sqrtf(dot(d,d));if(D>34)continue;d=(V){d.x/D,d.y/D,d.z/D};float c=dot(d,sn)*.8f+.2f*dot(d,n);if(c<=0||hit(o,d,D)<D-.05f)continue;float e=c*10/(D*D+5)/6;li[j][2]+=lc[q].x*e;li[j][3]+=lc[q].y*e;li[j][4]+=lc[q].z*e;}}
 for(int pass=0;pass<2;pass++){                                                                              // smooth it, but never over a corner
#pragma omp parallel for schedule(dynamic,16)
  for(int Y=0;Y<L;Y++)for(int X=0;X<L;X++){long j=(long)Y*L+X;int i=who[1][j];if(i<0)continue;float s[5]={0},w=0;for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++){int a=X+x*(pass+1),b=Y+y*(pass+1);if(a<0||b<0||a>=L||b>=L)continue;long q=(long)b*L+a;int k=who[1][q];if(k<0||t[k].id!=t[i].id)continue;float g=exp(-(x*x+y*y)/3.f);w+=g;for(int c=0;c<5;c++)s[c]+=g*li[q][c];}for(int c=0;c<5;c++)lb[j][c]=s[c]/w;}
  void*z=li;li=lb;lb=z;}
 unsigned char*out=calloc((long)N*N,4);
#pragma omp parallel for schedule(dynamic,8)
 for(int Y=0;Y<N;Y++)for(int X=0;X<N;X++){long j=(long)Y*N+X;int i=who[0][j];if(i<0)continue;const Tri*q=&t[i];AT(0,X,Y,i,A,B,C);At a;a.t=q;a.p=MIX(q->p,A,B,C);a.n=nrm(MIX(q->n,A,B,C));V p=a.p,T={q->T[0],q->T[1],q->T[2]},Bv={q->B[0],q->B[1],q->B[2]};
  if(q->cyl){float an=atan2f(p.z-q->cz,p.x-q->cx);a.u=an*q->R;a.v=p.y;}else{a.u=dot(p,T);a.v=dot(p,Bv);}
  a.wear=a.inner=a.quoin=a.top=9;a.ax=a.ad=9;a.aid=0;
  for(int e=0;e<q->count;e++){Edge*E=&ed[q->first+e];V ab=sub(E->b,E->a),ap=sub(p,E->a);float l2=dot(ab,ab)+1e-9f,s=dot(ap,ab)/l2,c=cl(s);V z=sub(ap,(V){ab.x*c,ab.y*c,ab.z*c});float d=sqrtf(dot(z,z));if(E->kind&1&&d<a.wear)a.wear=d;if(E->kind&2&&d<a.inner)a.inner=d;if(E->kind&4&&d<a.quoin&&s>-.01f&&s<1.01f){a.quoin=d;a.aid=q->first+e;}
   if(E->kind&8&&d<a.ad&&s>-.02f&&s<1.02f){float l=sqrtf(l2);int k=fmaxf(1,roundf(l/.42f));a.ad=d;a.ax=c*k*.9999f+100*(e+1);if(d<.44f)a.aid=q->first+e;}
   if(E->kind&16&&s>-.05f&&s<1.05f){float y=mx(E->a.y,E->b.y,c)-p.y;if(y>0&&y<a.top)a.top=y;}}
  P o,o1,o2;float h=heightAt(&a,0,0,&o);float st=fmaxf(px*1.2f,.008f),hu=heightAt(&a,st,0,&o1),hv=heightAt(&a,0,st,&o2);float dep=q->mat==PLANK||q->mat==ROOF||q->mat==BEAM?.010f:.022f,gu=(hu-h)*dep/st,gv=(hv-h)*dep/st;
  int side=fabsf(a.n.y)<.55f,up=a.n.y>.55f;float lx=side?.30f:.35f,ly=side?.62f:.35f,lz=.72f;float k=(-gu*lx-gv*ly+lz)/sqrtf(gu*gu+gv*gv+1)/lz;k=mx(1,k,.95f);k=k<.25f?.25f:k>1.55f?1.55f:k;                         // light from above over the little heights
  float c[3];float r1=rnd(o.id,7,1),r2=rnd(o.id,7,2),r3=rnd(o.id,7,3);float low=sm(1-p.y/4.5f),n1=fb(p,.55f,5,61),n2=fb(p,2.6f,5,62),n3=fb(p,23,3,63);
  int wood=q->mat==PLANK||q->mat==BEAM||q->mat==ROOF;
  if(!wood){c[0]=122;c[1]=119;c[2]=110;{float big=vn(p.x*.11f,p.y*.13f,p.z*.11f,64);col(c,0x948A76,cl(sm(r1*1.7f-.65f)*.50f+.30f*sm(big)));col(c,0x6C7072,cl(sm(r2*1.8f-.9f)*.45f+.30f*sm(-big)));}col(c,0x7A6758,sm((r3-.90f)/.08f)*.40f);float tone=.79f+.36f*rnd(o.id,7,4);tone*=1+.13f*n2+.10f*n3;for(int m=0;m<3;m++)c[m]*=tone;
   col(c,0x55524A,cl(.5f*sm(n1*1.1f-.1f)));float joint=1-sm(o.d/.030f);if(q->mat==SLAB)joint=0;col(c,q->mat==FLAGS?0x3A3B26:0x4B473D,joint*.85f);
   float st1=vn(a.u*3.1f,p.y*.10f,q->id*3.3f,71)*.6f+vn(a.u*9.3f,p.y*.16f,q->id*1.7f,72)*.5f;if(side&&a.top<7){float w=sm((st1+.12f)/.55f)*expf(-a.top/2.6f);col(c,0x2E2D28,w*.62f);float lime=sm((-st1-.35f)/.3f)*expf(-a.top/1.5f);col(c,0xB6B3A6,lime*.30f);}   // dark and chalky streaks under the edges
   float wear=sm(1-a.wear/(.05f+.04f*n2));col(c,0xB4AE9E,wear*.42f);float dirt=sm(1-a.inner/.5f);col(c,0x3A352B,dirt*.35f*(.7f+.5f*n2));col(c,0x453D30,low*low*.45f*sm(.5f+.8f*n1));
   float ms=n1*.55f+n2*.42f+.55f*joint+.60f*low+(up?.12f:0)+(a.top<1.2f&&side?.12f:0)-.56f;if(q->mat==FLAGS)ms-=.06f;ms=sm(ms/.42f);float mg=.5f+.5f*n3+.3f*n2;float open=li[0]?1:1;(void)open;c[0]=mx(c[0],mx(48,104,cl(mg)),ms*.80f);c[1]=mx(c[1],mx(60,114,cl(mg)),ms*.80f);c[2]=mx(c[2],mx(26,52,cl(mg)),ms*.80f);
   float lich=sm((vn(p.x*6.1f,p.y*6.1f,p.z*6.1f,73)+.45f*vn(p.x*21,p.y*21,p.z*21,74)-.66f)/.16f)*sm(n1+.4f)*(1-joint);col(c,r1>.5f?0xA9AD98:0xA2925A,lich*.55f);
   if(ms>.02f)k=mx(k,1+.22f*n3,ms*.7f);if(joint>0)k*=mx(1,.62f,joint);}
  else{float g=grain(a.u,a.v,(o.id&255)*.37f,p);float w=q->mat==ROOF?1:p.y<.2f?.5f:.55f;c[0]=mx(96,112,w);c[1]=mx(74,103,w);c[2]=mx(52,90,w);float tone=(.70f+.5f*rnd(o.id,7,4))*(1+.20f*g+.08f*n2);for(int m=0;m<3;m++)c[m]*=tone;col(c,0x3A2C20,cl(.45f*sm(g*-1.2f)));
   if(q->mat!=BEAM){float jo=1-sm(o.d/.013f);col(c,0x17120D,jo*.9f);k*=mx(1,.55f,jo);float x=fabsf(o.along-.11f),bw=q->mat==ROOF?.34f:.29f,v=a.v/bw;v=(fabsf(v-floorf(v)-.5f)-.26f)*bw;float nd=hypotf(x,v);col(c,0x1E1A17,sm((.017f-nd)/.008f)*.9f);col(c,0x4A2E1C,sm((.05f-nd)/.05f)*.35f);}
   else{float wear=sm(1-a.wear/.035f);col(c,0xA08A6C,wear*.45f);}
   float ms=sm((n1*.6f+n2*.5f-(q->mat==ROOF?.42f:.95f)-(up?0:.4f))/.4f);col(c,0x4E5C2A,ms*.6f);col(c,0x3A332A,low*.35f*sm(.4f+n1));}
  // the shade of the whole castle, from the small picture
  float fx=(X+.5f)*L/N-.5f,fy=(Y+.5f)*L/N-.5f;int x0=floorf(fx),y0=floorf(fy);float s[5]={0},w=0;for(int y=0;y<2;y++)for(int x=0;x<2;x++){int a_=x0+x,b_=y0+y;if(a_<0||b_<0||a_>=L||b_>=L)continue;long z=(long)b_*L+a_;int k2=who[1][z];if(k2<0||t[k2].id!=q->id)continue;float g=(x?fx-x0:1-fx+x0)*(y?fy-y0:1-fy+y0)+1e-4f;w+=g;for(int m=0;m<5;m++)s[m]+=g*li[z][m];}
  if(w<=0){s[0]=.45f;s[1]=.6f;w=1;}for(int m=0;m<5;m++)s[m]/=w;
  float sky=powf(cl(s[0]*1.05f),.80f),am=(q->mat==FLAGS?.88f:1.f)*(.20f+1.05f*sky)*(.42f+.62f*s[1]);float amb[3]={am*.985f,am,am*1.02f};
  for(int m=0;m<3;m++){float e=c[m]*k*(amb[m]+s[2+m]);e=e<150?e:150+105*(1-expf(-(e-150)/105));out[j*4+m]=e<0?0:e>255?255:(int)(e+rnd(X,Y,m));}out[j*4+3]=255;}
 f=fopen(argv[2],"wb");fwrite(out,4,(long)N*N,f);fclose(f);return 0;}
