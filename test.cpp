#include "Links.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <set>
using namespace rift;
bool covers(const Gate& g,Pos p){
 int a=p.x-g.x,b=p.z-g.z;
 int along=g.alongX?a:b;
 return !(g.alongX?b:a)&&along>=0&&along<g.w&&p.y>=g.y&&p.y<g.y+g.h;
}
Gate a{0,-18,64,8,2,3,true},b{1,0,50,0,2,3,false};
Kind landscape(Pos p){
 if(covers(a,p))return Portal;
 int u=p.x-a.x,v=p.y-a.y,n=p.z-a.z;
 if(v<0)return Grass;
 if((u==-1||u==2||v==3)&&n==0&&u>=-1&&u<=2&&v<=3)return Obsidian;
 if(n>0)return Sand;
 if(n<-10&&v<=2+(u+15)%3)return Leaves;
 if(n<=-5&&n>=-7&&u==0&&v<4)return Log;
 if(abs(n+6)+abs(u)+abs(v-4)<=3)return Leaves;
 if(n==-4&&u==2&&v<2)return Boards;
 return Air;
}
Kind cavern(Pos p){
 if(covers(b,p))return Portal;
 int u=p.z,v=p.y-b.y,n=-p.x;
 if(n>0)return Quartz;
 if(v<0)return n<-2?Lava:Netherrack;
 if(n<-13||v>7)return Netherrack;
 if(n==-8&&u==1)return Lava;
 if(n<-3&&u<-1&&v<2)return Blackstone;
 if(n==-5&&u==3)return Basalt;
 if(n==-6&&u==0&&v>3)return Glow;
 return Air;
}
int main(){
 assert(material("minecraft:portal")==Portal);
 assert(material("minecraft:warped_nylium")==Warped);
 assert(material("minecraft:end_portal")!=Portal);
 for(bool axis:{true,false})for(int size:{1,2,10,21,22}){
   auto g=a;g.alongX=axis;g.w=size;g.h=size+1>21?21:size+1;
   auto r=locate(g.at(size-1,g.h-1),0,[&](Pos p){return covers(g,p);});
   if(size<2||size>21)assert(!r);else assert(g==r);
 }
 assert(!locate(a.at(0,0),0,[](Pos p){return covers(a,p)&&p.y!=a.y+1;}));
 Timer t{{5,1,6},300,5,0,80};
 assert(!accelerate(t)&&t.cooldown==5&&t.elapsed==0);
 t.cooldown=0;t.threshold=0;assert(!accelerate(t));
 t.threshold=80;assert(accelerate(t)&&t.elapsed==80&&t.threshold==80&&t.cooldownDuration==300);
 assert(!accelerate(t));
 Links book;
 book.enter(0,0);assert(!book.touch(a,1,landscape));
 book.touch(a,2,[](Pos){assert(false);return Air;});
 assert(book.links.empty());
 book.enter(1,200);assert(book.pending==a);
 assert(book.touch(b,201,cavern)&&!book.pending&&book.links.size()==2);
 auto yes=[](Gate){return true;};
 auto win=book.visible(0,51,2,20,yes);
 assert(win.size()==1&&win[0].entry==b&&win[0].exit->gate==a);
 assert(book.visible(0,51,2,20,[](Gate){return false;}).empty());
 assert(book.visible(80,51,2,20,yes).empty());
 book.enter(0,1000);assert(book.touch(a,1001,landscape));
 auto other=book.visible(-17,65,8,20,yes);
 assert(other.size()==1&&other[0].exit->gate==b);
 book.enter(1,40000);assert(!book.pending);
 book.touch(b,40001,cavern);book.enter(0,40100);book.enter(0,55000);assert(!book.pending);
 int changed=0,side=0;
 std::ofstream out("out/scene.ppm",std::ios::binary);
 constexpr int scaleFactor=3,width=70,height=105;
 out<<"P6\n"<<width*4*scaleFactor<<" "<<height*scaleFactor<<"\n255\n";
 for(int y=height*scaleFactor-1;y>=0;--y)for(int panel=0;panel<4;panel++)for(int x=0;x<width*scaleFactor;x++){
   float u=(x/scaleFactor+.5f)/35,v=(y/scaleFactor+.5f)/35;
   auto& w=panel<2?win[0]:other[0];
   auto c=w.pixel(u,v,panel%2?.45f:1.55f,1.62f,2.1f,0,true);
   if(c!=w.pixel(u,v,.45f,1.62f,2.1f,0,true))changed++;
   if(c!=w.pixel(u,v,1.55f,1.62f,-2.1f,0,true))side++;
   out.put(char(c>>16));out.put(char(c>>8));out.put(char(c));
 }
 assert(changed>10000&&side>10000);
 for(int i=0;i<38;i++){
    auto g=a;g.x+=i*50;
    book.touch(g,56000+1300*i,landscape);
 }
 assert(book.pictures.size()==32&&book.links.empty());
 puts("OK: aperture, cooldown, pairing, timeout, eviction, parallax, two sides");
}
