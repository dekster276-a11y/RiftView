#pragma once
#include <cstddef>
#include <compare>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>
namespace rift {
using std::abs;
using std::min;
using std::max;
struct Pos {int x,y,z;};
struct Gate {
 int dim,x,y,z,w,h;
 bool alongX;
 auto operator<=>(const Gate&)const=default;
 float cx()const{return x+(alongX?w:1)*.5f;}
 float cz()const{return z+(alongX?1:w)*.5f;}
 Pos at(int i,int j,int k=0)const{
   return {x+(alongX?i:-k),y+j,z+(alongX?k:i)};
 }
 float distance(float px,float py,float pz)const{
   float a=px-cx(),b=py-y,c=pz-cz();
   float u=max(0.f,abs(alongX?a:c)-w*.5f),v=b-std::clamp(b,0.f,float(h)),n=alongX?c:a;
   return u*u+v*v+n*n;
 }
};
template<class IsPortal> std::optional<Gate> locate(Pos p,int dim,IsPortal is){
 if(!is(p))return {};
 bool ax=is({p.x+1,p.y,p.z})||is({p.x-1,p.y,p.z});
 Gate g{dim,p.x,p.y,p.z,0,0,ax};
 for(int i=0;i<21&&is(g.at(0,-1));i++)--g.y;
 for(int i=0;i<21&&is(g.at(-1,0));i++)ax?--g.x:--g.z;
 while(g.w<=21&&is(g.at(g.w,0)))g.w++;
 while(g.h<=21&&is(g.at(0,g.h)))g.h++;
 if(g.w<2||g.h<3||g.w>21||g.h>21)return {};
 for(int j=1;j<g.h;j++)for(int i=1;i<g.w;i++)if(!is(g.at(i,j)))return {};
 return g;
}
struct Timer{Pos pos;int cooldownDuration,cooldown,elapsed,threshold;};
static_assert(sizeof(Timer)==28&&offsetof(Timer,elapsed)==20);
inline bool accelerate(Timer& t){
 if(t.cooldown!=0||t.threshold!=80||t.elapsed<0||t.elapsed>=80)return false;
 t.elapsed=t.threshold;return true;
}
enum Kind:uint8_t{Air,Portal,Rock,Soil,Grass,Log,Boards,Leaves,Water,Sand,Snow,Lava,Brick,Obsidian,Netherrack,Basalt,Blackstone,Glow,Quartz,Soul,Crimson,Warped,Magma,Gold,Ice,Cobble,Deep,Gravel,Clay,Metal,Prismarine,Amethyst,Moss,Endstone,Glass,Red,DyeBlue,DyeYellow};
using Color=uint32_t;
constexpr Color rgb[]={0,0,0x939393,0x966340,0x77ae46,0x795237,0xcb965c,0x408239,0x306bbe,0xe6d296,0xf0faff,0xff7921,0xb65d48,0x241733,0x914643,0x625e68,0x393346,0xffda73,0xead8c7,0x715242,0xa12a44,0x218d81,0xeb4c0b,0xf7c638,0x89c4ea,0x787777,0x474852,0x8e8785,0xb4765d,0xc0c4c6,0x449d94,0x9c6ed4,0x669840,0xdddca2,0xa4d8e6,0xbf3429,0x304daa,0xf0c13b};
inline Kind material(std::string_view n){
 if(n.starts_with("minecraft:"))n.remove_prefix(10);
 if(n=="portal"||n=="nether_portal")return Portal;
 if(n.empty()||n=="air"||n=="cave_air"||n=="void_air"||n=="short_grass"||n=="tallgrass"||n=="tall_grass"||n=="vine"||n=="barrier"||n=="invisible_bedrock")return Air;
 static constexpr std::pair<std::string_view,Kind> names[]={
 {"torch",Air},{"flower",Air},{"roots",Air},{"sapling",Air},{"fire",Air},{"glass",Glass},{"obsidian",Obsidian},{"lava",Lava},{"water",Water},{"glowstone",Glow},{"lantern",Glow},{"shroomlight",Glow},{"magma",Magma},{"quartz",Quartz},{"gold",Gold},{"soul",Soul},{"warped",Warped},{"crimson",Crimson},{"wart",Crimson},{"blackstone",Blackstone},{"basalt",Basalt},{"nether_brick",Crimson},{"netherrack",Netherrack},{"deepslate",Deep},{"snow",Snow},{"ice",Ice},{"leaves",Leaves},{"grass",Grass},{"dirt",Soil},{"moss",Moss},{"gravel",Gravel},{"sand",Sand},{"log",Log},{"stem",Log},{"wood",Boards},{"planks",Boards},{"chest",Boards},{"crafting",Boards},{"fence",Log},{"brick",Brick},{"cobble",Cobble},{"terracotta",Clay},{"iron",Metal},{"prismarine",Prismarine},{"amethyst",Amethyst},{"end_stone",Endstone},{"red_",Red},{"blue_",DyeBlue},{"yellow_",DyeYellow},{"white_",Snow},{"black_",Blackstone},{"green_",Moss}};
 for(auto [s,k]:names)if(n.find(s)!=n.npos)return k;
 return Rock;
}
inline Color mix(Color a,Color b,int t){
 t=std::clamp(t,0,256);
 return ((((a&0xff00ff)*(256-t)+(b&0xff00ff)*t)>>8)&0xff00ff)|
        ((((a&0xff00)*(256-t)+(b&0xff00)*t)>>8)&0xff00);
}
inline Color scale(Color a,int t){
 auto c=[&](int i){return unsigned(std::clamp(int((a>>i)&255)*t/256,0,255))<<i;};
 return c(16)|c(8)|c(0);
}
inline bool emissive(Kind m){return m==Lava||m==Glow||m==Magma;}
inline bool open(Kind m){return m==Air||m==Portal||m==Glass;}
struct Volume{
 static constexpr int W=33,H=29,D=33,N=W*H*D;
 Gate gate;
 std::array<Kind,N> blocks{};
 std::array<uint8_t,N> light{};
 int left()const{return (W-gate.w)/2;}
 static int index(int x,int y,int z){return (y*D+z)*W+x;}
 static bool inside(int x,int y,int z){return unsigned(x)<W&&unsigned(y)<H&&unsigned(z)<D;}
 template<class Fetch> void capture(Fetch fetch){
   for(int j=0;j<H;j++)for(int k=0;k<D;k++)for(int i=0;i<W;i++){
     blocks[index(i,j,k)]=fetch(gate.at(i-left(),j-5,k-D/2));
   }
   illuminate();
 }
 void illuminate(){
   light.fill(0);
   std::deque<int> q;
   for(int z=0;z<D;z++)for(int x=0;x<W;x++){
     bool sky=gate.dim==0;
     for(int y=H-1;y>=0;y--){
       int i=index(x,y,z);Kind m=blocks[i];
       if(!open(m))sky=false;
       if(emissive(m)||sky||m==Portal){light[i]=m==Portal?9:15;q.push_back(i);}
     }
   }
   while(!q.empty()){
     int i=q.front();q.pop_front();
     if(light[i]<3)continue;
     int x=i%W,z=i/W%D,y=i/(W*D);
     auto spread=[&](int j){if(open(blocks[j])&&light[j]+1<light[i]){light[j]=light[i]-1;q.push_back(j);}};
     if(x)spread(i-1);
     if(x<W-1)spread(i+1);
     if(z)spread(i-W);
     if(z<D-1)spread(i+W);
     if(y)spread(i-W*D);
     if(y<H-1)spread(i+W*D);
   }
 }
 Color trace(float u,float v,float du,float dv,float dn,int time)const{
   float x=left()+u,y=5+v,z=D/2+.5f;
   const float norm=std::sqrt(du*du+dv*dv+dn*dn);
   if(norm<.00001f)return 0;
   du/=norm;dv/=norm;dn/=norm;
   int i=int(x),j=int(y),k=int(z);
   int sx=du<0?-1:1,sy=dv<0?-1:1,sz=dn<0?-1:1;
   auto inv=[](float d){return 1.f/max(.000001f,abs(d));};
   float ax=inv(du),ay=inv(dv),az=inv(dn);
   float tx=(sx>0?i+1-x:x-i)*ax,ty=(sy>0?j+1-y:y-j)*ay,tz=(sz>0?k+1-z:z-k)*az;
   Color fog=gate.dim?0x792622:mix(0xd8eeff,0x6ba3e8,int(max(0.f,dv)*320));
   int face=0;
   float t=0;
   bool glass=false;
   for(int count=0;count<84&&inside(i,j,k);count++){
     int l=light[index(i,j,k)];
     if(tx<=ty&&tx<=tz){t=tx;tx+=ax;i+=sx;face=0;}
     else if(ty<=tz){t=ty;ty+=ay;j+=sy;face=1;}
     else{t=tz;tz+=az;k+=sz;face=2;}
     if(!inside(i,j,k))break;
     Kind m=blocks[index(i,j,k)];
     if(open(m)){glass|=m==Glass;continue;}
     int a=int((face==0?z+dn*t:x+du*t)*16);
     int b=int((face==1?z+dn*t:y+dv*t)*16);
     uint32_t hash=uint32_t(a)*0x9e3779b9u+uint32_t(b)*0x53a9b4f1u+uint32_t(index(i,j,k))*11u;
     hash=(hash^(hash>>16))*0x7feb352du;
     int noise=int(hash>>26)-32;
     Color c=rgb[m];
     if(m==Grass&&face!=1&&(b&15)<12)c=rgb[Soil];
     if(m==Boards||m==Brick){if(!(b%4)||!((a+(b/4%2)*4)%8))noise-=45;}
     if(m==Log&&face!=1)noise+=(a%3)*15-18;
     if(m==Lava||m==Magma)c=mix(c,0xffde52,(a*31+b*13+time*5)&127);
     if(m==Water)noise+=((b+time)%5)*7;
     int shade=face==1?(sy<0?256:157):(face==0?206:225);
     if(!emissive(m))shade=shade*(96+min(160,l*11))/256;
     else shade=270;
     c=scale(c,shade+noise);
     if(glass)c=mix(c,0xa4d8e6,50);
     return mix(c,fog,min(195,int(t*t*(gate.dim?.58f:.28f))));
   }
   if(!gate.dim&&dv<-.03f)return mix(fog,0x668b5e,170);
   return glass?mix(fog,0xa4d8e6,50):fog;
 }
};
struct Window{
 Gate entry;
 std::shared_ptr<const Volume> exit;
 // Eye and aperture in local block coordinates, +N is the frame normal.
 Color pixel(float u,float v,float eyeU,float eyeV,float eyeN,int time,bool edge)const{
   const Gate& dst=exit->gate;
   const float sx=float(dst.w)/entry.w,sy=float(dst.h)/entry.h;
   auto c=exit->trace(u*sx,v*sy,(u-eyeU)*sx,(v-eyeV)*sy,-eyeN,time);
   float border=min(min(u,entry.w-u),min(v,entry.h-v));
   if(edge&&border<.085f)c=mix(c,0xc180ff,int((.085f-border)*2000));
   return c;
 }
};
}
