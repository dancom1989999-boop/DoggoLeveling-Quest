// Light for the houses of the better Titan Forest, worked out once: shade in corners, a sun from one side, and warm light around lamps and fires.
// stdin: many times { counts: corners, boxes, lamps; corners: place, normal, kind; boxes: 10 floats; lamps: place, strength; the sun's way }. stdout: one float (0..1) per corner.
#include <cstdio>
#include <cmath>
#include <vector>
#include <unordered_map>
#include <thread>
#include <string>
#include <cstring>
#include <algorithm>
struct V{float x,y,z;};struct Box{V c,h;float R[3][3];float r;};
static V sub(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}static V add(V a,V b,float t){return{a.x+b.x*t,a.y+b.y*t,a.z+b.z*t};}static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static std::vector<Box> bs;
static float hit(const std::vector<const Box*>&l,V o,V d,float far){
    float best=far;for(auto*b:l){V p=sub(o,b->c);float t0=.0f,t1=best;bool ok=true;const float*h=&b->h.x;
        for(int i=0;i<3&&ok;i++){float q=b->R[0][i]*p.x+b->R[1][i]*p.y+b->R[2][i]*p.z,v=b->R[0][i]*d.x+b->R[1][i]*d.y+b->R[2][i]*d.z;if(fabsf(v)<1e-6f){ok=fabsf(q)<=h[i];continue;}float a=(-h[i]-q)/v,e=(h[i]-q)/v;if(a>e)std::swap(a,e);t0=std::max(t0,a);t1=std::min(t1,e);ok=t0<=t1;}
        if(ok&&t0>.001f)best=t0;}
    return best;}
int main(){int n[3];
    while(fread(n,4,3,stdin)==3){std::vector<float> c(n[0]*7),lm(n[2]*4);std::vector<float> bx(n[1]*10);V sun;float scale;fread(c.data(),4,c.size(),stdin);fread(bx.data(),4,bx.size(),stdin);fread(lm.data(),4,lm.size(),stdin);fread(&sun,4,3,stdin);fread(&scale,4,1,stdin);
        bs.clear();for(int i=0;i<n[1];i++){float*q=&bx[i*10];Box b;b.c={q[0],q[1],q[2]};b.h={q[3],q[4],q[5]};float x=q[6],y=q[7],z=q[8],w=q[9];float R[3][3]={{1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)},{2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)},{2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)}};memcpy(b.R,R,36);b.r=sqrtf(dot(b.h,b.h));bs.push_back(b);}
        std::vector<float> out(n[0]);std::vector<int> same(n[0],-1),todo;std::unordered_map<std::string,int> seen;
        for(int i=0;i<n[0];i++){char k[80];float*q=&c[i*7];snprintf(k,80,"%.1f %.1f %.1f %.1f %.1f %.1f %d",q[0]/scale,q[1]/scale,q[2]/scale,q[3],q[4],q[5],(int)q[6]);auto f=seen.find(k);if(f!=seen.end())same[i]=f->second;else{seen[k]=i;todo.push_back(i);}}
        const int N=28;V dir[N];for(int i=0;i<N;i++){float u=(i+.5f)/N,r=sqrtf(u),a=i*2.39996f;dir[i]={r*cosf(a),sqrtf(1-u),r*sinf(a)};}
        float far=7*scale;auto work=[&](int part){for(size_t t=part;t<todo.size();t+=2){int i=todo[t];float*q=&c[i*7];V p={q[0],q[1],q[2]},nn={q[3],q[4],q[5]};
            if(q[6]==1){out[i]=1;continue;}
            V o=add(p,nn,.05f*scale);std::vector<const Box*> near;for(auto&b:bs){V d=sub(b.c,o);if(sqrtf(dot(d,d))<b.r+far)near.push_back(&b);}
            V up=fabsf(nn.y)<.9f?V{0,1,0}:V{1,0,0},x={up.y*nn.z-up.z*nn.y,up.z*nn.x-up.x*nn.z,up.x*nn.y-up.y*nn.x};float l=sqrtf(dot(x,x));x={x.x/l,x.y/l,x.z/l};V y={nn.y*x.z-nn.z*x.y,nn.z*x.x-nn.x*x.z,nn.x*x.y-nn.y*x.x};
            float open=0;for(int k=0;k<N;k++){V d={x.x*dir[k].x+nn.x*dir[k].y+y.x*dir[k].z,x.y*dir[k].x+nn.y*dir[k].y+y.y*dir[k].z,x.z*dir[k].x+nn.z*dir[k].y+y.z*dir[k].z};float h=near.empty()?far:hit(near,o,d,far),v=h/far;if(o.y+d.y*2*scale<0&&d.y<-.1f)v*=.55f;open+=v*(.62f+.38f*d.y);}
            open/=N;float s=.17f+.6f*open;
            float ds=dot(nn,sun);if(ds>0){float h=near.empty()?far*4:hit(near,o,sun,far*4);if(h>=far*3.9f)s+=.3f*ds;}
            float warm=0;for(int k=0;k<n[2];k++){V L={lm[k*4],lm[k*4+1],lm[k*4+2]},d=sub(L,o);float dd=sqrtf(dot(d,d));if(dd>8*scale||dd<.01f)continue;V w={d.x/dd,d.y/dd,d.z/dd};float g=dot(nn,w);if(g<-.2f)continue;if(!near.empty()&&hit(near,o,w,dd)<dd-.5f*scale)continue;float e=dd/scale/2.1f;warm+=lm[k*4+3]*(.35f+.65f*std::max(0.f,g))/(1+e*e);}
            s+=std::min(.7f,warm*1.25f);out[i]=std::min(1.f,q[6]==2?std::max(s,.75f):s);}};
        std::thread a(work,0),b(work,1);a.join();b.join();for(int i=0;i<n[0];i++)if(same[i]>=0)out[i]=out[same[i]];fwrite(out.data(),4,out.size(),stdout);fflush(stdout);}
    return 0;}
