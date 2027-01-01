// recast + detour for python: build a mesh from triangles, ask for ways
#include "Recast.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshBuilder.h"
#include "DetourNavMeshQuery.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <chrono>
// only the big pieces stay (bigger than most, in squares); of the wide ground only the biggest part of each piece counts as wide
static void pieces(rcCompactHeightfield &c,int most)
{
    std::vector<int> of(c.spanCount,-1),st; std::vector<int> cellx(c.spanCount),celly(c.spanCount);
    for(int y=0;y<c.height;y++) for(int x=0;x<c.width;x++){ const rcCompactCell &q=c.cells[x+y*c.width]; for(unsigned i=q.index;i<q.index+q.count;i++){cellx[i]=x;celly[i]=y;} }
    for(int pass=0;pass<2;pass++){
        std::fill(of.begin(),of.end(),-1); std::vector<int> size,parent; std::vector<int> big(c.spanCount,0);
        for(int i=0;i<c.spanCount;i++){ if(of[i]>=0||c.areas[i]==RC_NULL_AREA||(pass&&c.areas[i]==3)) continue; int k=size.size(); size.push_back(0); of[i]=k; st.push_back(i);
            while(!st.empty()){ int a=st.back(); st.pop_back(); size[k]++; for(int d=0;d<4;d++){ int con=rcGetCon(c.spans[a],d); if(con==RC_NOT_CONNECTED) continue; int nx=cellx[a]+rcGetDirOffsetX(d),ny=celly[a]+rcGetDirOffsetY(d),b=(int)c.cells[nx+ny*c.width].index+con; if(of[b]>=0||c.areas[b]==RC_NULL_AREA||(pass&&c.areas[b]==3)) continue; of[b]=k; st.push_back(b); } } }
        for(int i=0;i<c.spanCount;i++) if(of[i]>=0&&size[of[i]]<(pass?most/10:most)){ if(pass) c.areas[i]=3; else c.areas[i]=RC_NULL_AREA; }
    }
}
// no region reaches further than one square of so many cells: big ones with many holes in them go wrong
static void squares(rcCompactHeightfield &c,int side)
{
    int tx=c.width/side+1,ty=c.height/side+1,small=(int)(6/c.cs); std::vector<char> up(tx*ty,0);      // where the floor goes up, over a bridge: small squares, so that it follows
    for(int y=0;y<c.height;y++) for(int x=0;x<c.width;x++){ const rcCompactCell &q=c.cells[x+y*c.width]; for(unsigned i=q.index;i<q.index+q.count;i++) if(c.areas[i]!=RC_NULL_AREA&&c.bmin[1]+c.spans[i].y*c.ch>.5f) up[x/side+y/side*tx]=1; }
    auto key=[&](int x,int y){ int t=x/side+y/side*tx; return up[t]?(long long)1e9+(x/small)+(long long)(y/small)*100000:(long long)t; };
    std::vector<int> cx(c.spanCount),cy(c.spanCount),st; std::vector<unsigned short> to(c.spanCount,0); int k=1;
    for(int y=0;y<c.height;y++) for(int x=0;x<c.width;x++){ const rcCompactCell &q=c.cells[x+y*c.width]; for(unsigned i=q.index;i<q.index+q.count;i++){cx[i]=x;cy[i]=y;} }
    for(int i=0;i<c.spanCount;i++){ if(!c.spans[i].reg||to[i]) continue; if(k>32000){fprintf(stderr,"too many regions\n");break;} to[i]=k; st.push_back(i);
        while(!st.empty()){ int a=st.back(); st.pop_back(); for(int d=0;d<4;d++){ int con=rcGetCon(c.spans[a],d); if(con==RC_NOT_CONNECTED) continue; int nx=cx[a]+rcGetDirOffsetX(d),ny=cy[a]+rcGetDirOffsetY(d),b=(int)c.cells[nx+ny*c.width].index+con;
            if(to[b]||c.spans[b].reg!=c.spans[a].reg||key(nx,ny)!=key(cx[a],cy[a])||c.areas[a]!=c.areas[b]) continue; to[b]=k; st.push_back(b); } } k++; }
    for(int i=0;i<c.spanCount;i++) c.spans[i].reg=to[i]; c.maxRegions=k;
}
struct H { dtNavMesh *m=0; dtNavMeshQuery *q=0; rcPolyMesh *pm=0; rcPolyMeshDetail *dm=0; double ms=0; };
extern "C" {
// area per triangle: 0 solid (not walkable), 63 ground. radius: erode. wide: what is closer than this to an edge gets area 3
H *nav_build(const float *v,int nv,const int *t,int nt,const unsigned char *area,const float *bmin,const float *bmax,float cs,float ch,float height,float climb,float radius,float wide,int minRegion,float simp,float edge,int most)
{
    auto t0=std::chrono::steady_clock::now(); struct Say:rcContext{void doLog(const rcLogCategory,const char*m,const int)override{if(strncmp(m,"Build",5))fprintf(stderr,"recast: %s\n",m);}}ctx; H *h=new H; int w,d; rcCalcGridSize(bmin,bmax,cs,&w,&d);
    rcHeightfield *hf=rcAllocHeightfield(); rcCreateHeightfield(&ctx,*hf,w,d,bmin,bmax,cs,ch);
    int wh=(int)ceilf(height/ch), wc=(int)floorf(climb/ch);
    for(int i=0;i<nt;i++) rcRasterizeTriangle(&ctx,v+t[i*3]*3,v+t[i*3+1]*3,v+t[i*3+2]*3,area[i],*hf,wc);
    rcFilterWalkableLowHeightSpans(&ctx,wh,*hf);
    rcCompactHeightfield *c=rcAllocCompactHeightfield(); if(!rcBuildCompactHeightfield(&ctx,wh,wc,*hf,*c)) return 0; rcFreeHeightField(hf);
    std::vector<unsigned char> keep(c->areas,c->areas+c->spanCount);
    if(wide>0){ rcErodeWalkableArea(&ctx,(int)roundf(wide/cs),*c); std::vector<unsigned char> big(c->areas,c->areas+c->spanCount); memcpy(c->areas,keep.data(),c->spanCount); rcErodeWalkableArea(&ctx,(int)roundf(radius/cs),*c); for(int i=0;i<c->spanCount;i++) if(c->areas[i]!=RC_NULL_AREA&&big[i]==RC_NULL_AREA) c->areas[i]=3; }
    else if(radius>0) rcErodeWalkableArea(&ctx,(int)roundf(radius/cs),*c);
    if(most>0) pieces(*c,most);
    rcBuildDistanceField(&ctx,*c); rcBuildRegions(&ctx,*c,0,minRegion,400);
    if(most>0) squares(*c,(int)((c->width*cs>1500?96:48)/cs)); rcContourSet *cset=rcAllocContourSet(); rcBuildContours(&ctx,*c,simp,(int)(edge/cs),*cset);
    h->pm=rcAllocPolyMesh(); if(!rcBuildPolyMesh(&ctx,*cset,6,*h->pm)) return 0;
    h->dm=rcAllocPolyMeshDetail(); rcBuildPolyMeshDetail(&ctx,*h->pm,*c,3.f,1.f,*h->dm);
    rcFreeCompactHeightfield(c); rcFreeContourSet(cset);
    rcPolyMesh *pm=h->pm; for(int i=0;i<pm->npolys;i++) pm->flags[i]= pm->areas[i]==3?2:1;
    dtNavMeshCreateParams p; memset(&p,0,sizeof p); p.verts=pm->verts;p.vertCount=pm->nverts;p.polys=pm->polys;p.polyAreas=pm->areas;p.polyFlags=pm->flags;p.polyCount=pm->npolys;p.nvp=pm->nvp;p.detailMeshes=h->dm->meshes;p.detailVerts=h->dm->verts;p.detailVertsCount=h->dm->nverts;p.detailTris=h->dm->tris;p.detailTriCount=h->dm->ntris;
    p.walkableHeight=height;p.walkableRadius=radius;p.walkableClimb=climb; rcVcopy(p.bmin,pm->bmin);rcVcopy(p.bmax,pm->bmax);p.cs=cs;p.ch=ch;p.buildBvTree=true; unsigned char *nd=0;int ns=0;
    if(!dtCreateNavMeshData(&p,&nd,&ns)) { fprintf(stderr,"no data, %d polys %d verts\n",pm->npolys,pm->nverts); return 0; }
    h->m=dtAllocNavMesh(); h->m->init(nd,ns,DT_TILE_FREE_DATA); h->q=dtAllocNavMeshQuery(); h->q->init(h->m,60000);
    h->ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(); return h;
}
double nav_ms(H*h){return h->ms;}
int nav_sample(H *h,const float *p,float r,int flags,float *o,unsigned *ref){ dtQueryFilter f; f.setIncludeFlags(flags); float e[3]={r,20,r}; dtPolyRef q=0; h->q->findNearestPoly(p,e,&f,&q,o); *ref=q; return q!=0; }
// returns the number of corners; *full 1 whole way, 0 a part
int nav_path(H *h,const float *a,const float *b,float r,int flags,float cost,float *out,int most,int *full)
{
    dtQueryFilter f; f.setIncludeFlags(flags); f.setAreaCost(3,cost); float e[3]={r,20,r},pa[3],pb[3]; dtPolyRef ra=0,rb=0; h->q->findNearestPoly(a,e,&f,&ra,pa); h->q->findNearestPoly(b,e,&f,&rb,pb); *full=0; if(!ra||!rb) return 0;
    static dtPolyRef poly[20000]; int n=0; dtStatus s=h->q->findPath(ra,rb,pa,pb,&f,poly,&n,20000); if(dtStatusFailed(s)||!n) return 0; *full= poly[n-1]==rb; if(!*full) { bool over; h->q->closestPointOnPoly(poly[n-1],pb,pb,&over); }
    int c=0; h->q->findStraightPath(pa,pb,poly,n,out,0,0,&c,most); return c;
}
void nav_size(H *h,int *o){ o[0]=h->pm->npolys;o[1]=h->pm->nverts;o[2]=h->dm->ntris;o[3]=h->dm->nverts; }
// which polygons hang together, on the whole mesh (flags: which ones count)
int nav_islands(H *h,int flags,int *of){ const dtMeshTile *t=((const dtNavMesh*)h->m)->getTile(0); int n=t->header->polyCount,k=0; for(int i=0;i<n;i++) of[i]=-1; std::vector<int> st; for(int i=0;i<n;i++){ if(of[i]>=0||!(t->polys[i].flags&flags)) continue; st.push_back(i); of[i]=k; while(!st.empty()){ int a=st.back(); st.pop_back(); const dtPoly &p=t->polys[a]; for(int e=0;e<p.vertCount;e++){ int b=p.neis[e]-1; if(p.neis[e]&&!(p.neis[e]&DT_EXT_LINK)&&of[b]<0&&(t->polys[b].flags&flags)){of[b]=k;st.push_back(b);} } } k++; } return k; }
void nav_poly(H *h,int i,int *nv,float *v,int *area){ const rcPolyMesh *p=h->pm; int n=0; for(int k=0;k<p->nvp;k++){ unsigned short a=p->polys[i*p->nvp*2+k]; if(a==RC_MESH_NULL_IDX) break; v[n*3]=p->bmin[0]+p->verts[a*3]*p->cs; v[n*3+1]=p->bmin[1]+p->verts[a*3+1]*p->ch; v[n*3+2]=p->bmin[2]+p->verts[a*3+2]*p->cs; n++; } *nv=n; *area=p->areas[i]; }
void nav_detail(H *h,int i,int *nv,float *v,int *nt,unsigned char *t){ const unsigned *m=h->dm->meshes+i*4; *nv=m[1];*nt=m[3]; memcpy(v,h->dm->verts+m[0]*3,m[1]*12); memcpy(t,h->dm->tris+m[2]*4,m[3]*4); }
void nav_index(H *h,int i,int *ix){ const rcPolyMesh *p=h->pm; for(int k=0;k<p->nvp;k++){ unsigned short a=p->polys[i*p->nvp*2+k]; ix[k]=a==RC_MESH_NULL_IDX?-1:a; } }
void nav_free(H *h){ if(!h) return; dtFreeNavMeshQuery(h->q); dtFreeNavMesh(h->m); rcFreePolyMesh(h->pm); rcFreePolyMeshDetail(h->dm); delete h; }
}
