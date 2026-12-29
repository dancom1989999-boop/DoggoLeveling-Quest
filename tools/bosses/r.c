#include <math.h>
#include <stdlib.h>
// uv triangles into a picture: out[h][w][k] from corner values; mask
void raster(int w,int h,int n,const float*uv,const float*val,int k,float*out,unsigned char*mask){
 for(int t=0;t<n;t++){const float*u=uv+t*6;double x[3],y[3];for(int i=0;i<3;i++){x[i]=u[i*2]*w-.5;y[i]=(1-u[i*2+1])*h-.5;}
  double A=(x[1]-x[0])*(y[2]-y[0])-(x[2]-x[0])*(y[1]-y[0]);if(fabs(A)<1e-9)continue;
  int x0=floor(fmin(x[0],fmin(x[1],x[2]))),x1=ceil(fmax(x[0],fmax(x[1],x[2]))),y0=floor(fmin(y[0],fmin(y[1],y[2]))),y1=ceil(fmax(y[0],fmax(y[1],y[2])));
  if(x1-x0>w*2||y1-y0>h*2)continue;
  for(int py=y0;py<=y1;py++)for(int px=x0;px<=x1;px++){double b=((px-x[0])*(y[2]-y[0])-(x[2]-x[0])*(py-y[0]))/A,c=((x[1]-x[0])*(py-y[0])-(px-x[0])*(y[1]-y[0]))/A,a=1-b-c;double e=-.0001;if(a<e||b<e||c<e)continue;
   int qx=((px%w)+w)%w,qy=((py%h)+h)%h;long o=(long)qy*w+qx;mask[o]=1;const float*v=val+(long)t*3*k;for(int j=0;j<k;j++)out[o*k+j]=a*v[j]+b*v[k+j]+c*v[2*k+j];}}}
// noise smeared along a direction field
void lic(int w,int h,const float*dir,const float*src,float*out,int len){
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){double s=src[(long)y*w+x],W=1;for(int sg=-1;sg<=1;sg+=2){double px=x,py=y,lx=0,ly=0;for(int i=1;i<=len;i++){int ix=((int)lround(px)%w+w)%w,iy=((int)lround(py)%h+h)%h;const float*d=dir+((long)iy*w+ix)*2;double dx=d[0],dy=d[1];if(i==1){dx*=sg;dy*=sg;}else if(dx*lx+dy*ly<0){dx=-dx;dy=-dy;}px+=dx;py+=dy;lx=dx;ly=dy;ix=((int)lround(px)%w+w)%w;iy=((int)lround(py)%h+h)%h;double g=1-(double)i/(len+1);s+=src[(long)iy*w+ix]*g;W+=g;}}out[(long)y*w+x]=s/W;}}
static inline float hs(int x,int y,int z){unsigned n=x*374761393u+y*668265263u+z*2147483647u;n=(n^(n>>13))*1274126177u;return ((n^(n>>16))&0xffffff)/16777215.f;}
void noise3(long n,const float*p,float f,float*o){for(long i=0;i<n;i++){float x=p[i*3]*f,y=p[i*3+1]*f,z=p[i*3+2]*f;int a=floorf(x),b=floorf(y),c=floorf(z);x-=a;y-=b;z-=c;x=x*x*(3-2*x);y=y*y*(3-2*y);z=z*z*(3-2*z);float r=0;for(int d=0;d<8;d++)r+=hs(a+(d&1),b+(d>>1&1),c+(d>>2))*((d&1)?x:1-x)*((d>>1&1)?y:1-y)*((d>>2)?z:1-z);o[i]=r;}}
// distance to the nearest and second nearest scattered point: cracks
void cells(long n,const float*p,float f,float*o){for(long i=0;i<n;i++){float x=p[i*3]*f,y=p[i*3+1]*f,z=p[i*3+2]*f;int a=floorf(x),b=floorf(y),c=floorf(z);float d1=9,d2=9;for(int u=-1;u<2;u++)for(int v=-1;v<2;v++)for(int w=-1;w<2;w++){float X=a+u+hs(a+u,b+v,c+w)-x,Y=b+v+hs(a+u+57,b+v+13,c+w)-y,Z=c+w+hs(a+u,b+v+91,c+w+31)-z,d=X*X+Y*Y+Z*Z;if(d<d1){d2=d1;d1=d;}else if(d<d2)d2=d;}o[i]=sqrtf(d2)-sqrtf(d1);}}
