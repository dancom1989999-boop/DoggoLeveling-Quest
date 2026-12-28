// Can people get into every room? A body of the game's own size (2 m high, half a metre wide, steps of 0.3 m) goes through the boxes you bump into.
// Reads the rooms.bin of forest.py or camp.py ($ROOMS). Two ways: on foot from outside, and through the air with the hooks.   g++ -O3 -march=native -o enter enter.cpp
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <queue>
#include <algorithm>
struct Box{float c[3],h[3],R[3][3];};
struct Mark{float p[3];int walk;char name[20];};
static std::vector<Box> bs;
static bool span(const Box&b,float x,float z,float&lo,float&hi){          // where a line straight up goes through it
    float t0=-1e9f,t1=1e9f,o[3]={x-b.c[0],-b.c[1],z-b.c[2]};
    for(int i=0;i<3;i++){float d=b.R[1][i],q=b.R[0][i]*o[0]+b.R[1][i]*o[1]+b.R[2][i]*o[2];if(fabsf(d)<1e-6f){if(fabsf(q)>b.h[i])return false;continue;}float a=(-b.h[i]-q)/d,e=(b.h[i]-q)/d;if(a>e)std::swap(a,e);t0=std::max(t0,a);t1=std::min(t1,e);}
    if(t0>t1)return false;lo=t0;hi=t1;return true;}
int main(int argc,char**argv){
    const char*from=getenv("ROOMS");FILE*f=fopen(from?from:"/tmp/rooms.bin","rb");if(!f)return 1;char nm[13]={0};int h[2],bad=0,all=0;float ground;
    while(fread(nm,1,12,f)==12){
        fread(h,4,2,f);fread(&ground,4,1,f);bs.clear();
        for(int i=0;i<h[0];i++){float q[10];fread(q,4,10,f);Box b;memcpy(b.c,q,12);memcpy(b.h,q+3,12);float x=q[6],y=q[7],z=q[8],w=q[9];float R[3][3]={{1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)},{2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)},{2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)}};memcpy(b.R,R,36);bs.push_back(b);}
        std::vector<Mark> ms(h[1]);for(auto&m:ms){fread(m.p,4,3,f);fread(&m.walk,4,1,f);fread(m.name,1,20,f);}
        if(ms.empty()||(argc>1&&strcmp(argv[1],nm)))continue;
        float lo[3]={1e9,ground,1e9},hi[3]={-1e9,0,-1e9};
        for(auto&b:bs)for(int a=0;a<3;a++){float e=fabsf(b.R[a][0])*b.h[0]+fabsf(b.R[a][1])*b.h[1]+fabsf(b.R[a][2])*b.h[2];if(a!=1)lo[a]=std::min(lo[a],b.c[a]-e);hi[a]=std::max(hi[a],b.c[a]+e);}
        float S=strcmp(nm,"giant")?.15f:.3f;int nx=(int)((hi[0]-lo[0]+6)/S),nz=(int)((hi[2]-lo[2]+6)/S);float ox=lo[0]-3,oz=lo[2]-3;
        std::vector<std::vector<std::pair<float,float>>> col(nx*nz);                     // solid parts over every spot
        for(auto&b:bs){float ex=fabsf(b.R[0][0])*b.h[0]+fabsf(b.R[0][1])*b.h[1]+fabsf(b.R[0][2])*b.h[2],ez=fabsf(b.R[2][0])*b.h[0]+fabsf(b.R[2][1])*b.h[1]+fabsf(b.R[2][2])*b.h[2];
            for(int i=std::max(0,(int)((b.c[0]-ex-ox)/S)-1);i<=std::min(nx-1,(int)((b.c[0]+ex-ox)/S)+1);i++)for(int k=std::max(0,(int)((b.c[2]-ez-oz)/S)-1);k<=std::min(nz-1,(int)((b.c[2]+ez-oz)/S)+1);k++){float a=1e9,e=-1e9,y0,y1;
                for(int s=0;s<9;s++){float w=.12f;int u=s%3-1,v=s/3-1;if(span(b,ox+(i+.5f)*S+u*w*.6f,oz+(k+.5f)*S+v*w*.6f,y0,y1)){a=std::min(a,y0);e=std::max(e,y1);}}       // thin rails too
                if(e>a)col[i*nz+k].push_back({a,e});}}
        for(auto&c:col){c.push_back({ground-9,ground});std::sort(c.begin(),c.end());}
        int R=(int)ceilf(.2f/S);std::vector<std::pair<int,int>> disk;for(int i=-R;i<=R;i++)for(int k=-R;k<=R;k++)if((i*i+k*k)*S*S<=.22f*.22f)disk.push_back({i,k});
        auto clear=[&](int i,int k,float a,float e){for(auto&d:disk){int x=i+d.first,z=k+d.second;if(x<0||z<0||x>=nx||z>=nz)continue;for(auto&s:col[x*nz+z])if(s.second>a&&s.first<e)return false;}return true;};
        // on foot: every spot has some floors
        std::vector<std::vector<float>> fl(nx*nz);std::vector<std::vector<char>> on(nx*nz);
        for(int c=0;c<nx*nz;c++){for(auto&s:col[c])if(clear(c/nz,c%nz,s.second+.31f,s.second+2.12f)){bool dup=false;for(float y:fl[c])dup|=fabsf(y-s.second)<.03f;if(!dup)fl[c].push_back(s.second);}on[c].assign(fl[c].size(),0);}
        std::queue<std::pair<int,int>> q;
        for(int i=0;i<nx;i++)for(int k=0;k<nz;k++)if(!i||!k||i==nx-1||k==nz-1)for(size_t j=0;j<fl[i*nz+k].size();j++)if(fabsf(fl[i*nz+k][j]-ground)<.05f){on[i*nz+k][j]=1;q.push({i*nz+k,(int)j});}
        while(!q.empty()){auto [c,j]=q.front();q.pop();float y=fl[c][j];int i=c/nz,k=c%nz;for(int d=0;d<4;d++){int x=i+(d==0)-(d==1),z=k+(d==2)-(d==3);if(x<0||z<0||x>=nx||z>=nz)continue;int e=x*nz+z;for(size_t m=0;m<fl[e].size();m++)if(!on[e][m]&&fl[e][m]<=y+.31f&&fl[e][m]>=y-1.5f){on[e][m]=1;q.push({e,(int)m});}}}
        // through the air
        float V=.3f;int ny=(int)((hi[1]-ground+6)/V);std::vector<char> air((size_t)nx*nz*ny,0);std::queue<size_t> a;
        auto id=[&](int i,int y,int k){return((size_t)i*nz+k)*ny+y;};
        auto freeat=[&](int i,int y,int k){float b=ground+y*V+.02f;return clear(i,k,b,b+1.95f);};
        if(!getenv("ONFOOT"))for(int i=0;i<nx;i++)for(int k=0;k<nz;k++)for(int y:{0,ny-1})if((y==ny-1||!i||!k||i==nx-1||k==nz-1)&&freeat(i,y,k)){size_t n=id(i,y,k);if(!air[n]){air[n]=1;a.push(n);}}
        while(!a.empty()){size_t n=a.front();a.pop();int y=n%ny,c=n/ny,i=c/nz,k=c%nz;for(int d=0;d<6;d++){int x=i+(d==0)-(d==1),z=k+(d==2)-(d==3),w=y+(d==4)-(d==5);if(x<0||z<0||w<0||x>=nx||z>=nz||w>=ny)continue;size_t e=id(x,w,z);if(!air[e]&&freeat(x,w,z)){air[e]=1;a.push(e);}}}
        for(auto&m:ms){all++;int i0=(int)((m.p[0]-ox)/S),k0=(int)((m.p[2]-oz)/S),far=(int)(.75f/S);bool w=false,fly=false;
            for(int i=i0-far;i<=i0+far;i++)for(int k=k0-far;k<=k0+far;k++){if(i<0||k<0||i>=nx||k>=nz)continue;for(size_t j=0;j<fl[i*nz+k].size();j++)if(on[i*nz+k][j]&&fabsf(fl[i*nz+k][j]-m.p[1])<.35f)w=true;for(int y=std::max(0,(int)((m.p[1]-ground)/V)-1);y<=(int)((m.p[1]-ground)/V)+2&&y<ny;y++)if(air[id(i,y,k)])fly=true;}
            if((m.walk&&!w)||(!m.walk&&!fly&&!w)){bad++;printf("%-10s %-18s at %6.1f %5.1f %6.1f: on foot %s, through the air %s\n",nm,m.name,m.p[0],m.p[1],m.p[2],w?"yes":"NO",fly?"yes":"NO");}}
    }
    printf("%d places, %d can't be reached\n",all,bad);return 0;}
