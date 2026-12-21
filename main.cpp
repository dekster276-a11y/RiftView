#include <pl/Mod.hpp>
#include "Menu.hpp"
#include <dlfcn.h>
#include "Links.hpp"
#include <map>
#include <vector>
#include <unordered_map>
// Adapted from QYCottage/BedrockTools, see LICENSE.BedrockTools.
#include <jni.h>
#include <android/log.h>
#include <string_view>
extern "C" void* GlossHook(void*,void*,void**);
extern "C" void GlossHookDelete(void*);
#include <bedrocktools/sdk/input/MoveInput.hpp>
#include <atomic>
#include <link.h>
#include <cstring>
#include <mutex>
#include <array>
#include <thread>
#include <chrono>
#include <cmath>
#include <memory>
#include <string>
#include <algorithm>
#include "RenderState.hpp"
namespace bedrocktools::sdk {
struct Player {
    void* level(){return field<void*>(this, offsets::Actor::mLevel);}
    void* entityContext(){return reinterpret_cast<char*>(this)+offsets::Actor::mEntityContext;}
};
}
namespace {
using namespace bedrocktools;
std::atomic_bool ready{};
std::atomic<void*> client{};
sdk::Player* (*getLocal)(void*);
sdk::Player* localPlayer(){
    auto c=client.load();
    return c && ready ? getLocal(c) : nullptr;
}
uintptr_t base;
using namespace sdk::offsets;
using V=sdk::Vec3;
#define LOG(...) __android_log_print(ANDROID_LOG_INFO,"RiftView",__VA_ARGS__)
long long ms(){using namespace std::chrono;return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();}
using PlayerT=sdk::Player;
std::atomic<PlayerT*> actor{};

using namespace rift;
std::atomic_bool enabled{};
std::atomic<int> epoch{};
decltype(&pl::modmenu::setModuleEnabled) syncEnabled{};
std::mutex displayLock;
std::vector<Window> windows;
long long stamp=0;
void clearScene(){
 std::lock_guard lock(displayLock);
 ++epoch;windows.clear();stamp=0;
}
bool (*clientUpdate)(void*,bool,bool);
bool onClient(void*c,bool a,bool b){
 client=c;
 bool result=clientUpdate(c,a,b);
 actor=localPlayer();
 return result;
}
bool single(PlayerT*p,bool* multiple=nullptr){
 if(!p)return false;
 auto type=sdk::field<uintptr_t>(p,0);
 if(type!=base+0x13dba9a8&&type!=base+0x13db6d08)return false;
 auto level=p->level();
 if(!level||sdk::field<uintptr_t>(level,0)!=base+0x13db9ad8)return false;
 using Count=int(*)(void*);
 auto count=(Count)(base+0xfc5c8a8),users=(Count)(base+0xfc5c8c0);
 int n=count(level),u=users(level);
 if(multiple)*multiple=n>1||u>1;
 return n==1&&u==1;
}
struct Session{
 int generation=-1;
 void* level{};
 Links book;
 std::unordered_map<const char*,Kind> palette;
 long long lastScan=0;
 bool reported=false;
};
thread_local Session session;
struct World{
 void* src{};
 int dim=-1;
 explicit World(PlayerT* p){
   src=((void*(*)(void*))(base+0xf585cfc))(p);
   if(!src)return;
   dim=((int(*)(void*))(base+0xfcc3468))(src);
   int generation=epoch.load();
   if(session.generation!=generation||session.level!=p->level()){
     session=Session{};
     session.generation=generation;session.level=p->level();
     LOG("Solo world attached");
   }
   session.book.enter(dim,ms());
 }
 bool valid()const{return dim==0||dim==1;}
 Kind get(Pos pos)const{
   if(pos.y<(dim?0:-64)||pos.y>(dim?127:319))return Air;
   auto block=((void*(*)(void*,const Pos&))(base+0xfcc5b6c))(src,pos);
   if(!block)return Air;
   auto type=sdk::field<const char*>(block,Block::mBlockType);
   if(!type)return Air;
   auto& m=session.palette;
   auto i=m.find(type);
   if(i!=m.end())return i->second;
   auto n=type+BlockType::mNameInfo+NameInfo::mFullName;
   auto kind=sdk::field<unsigned>(n,HashedString::mStringKind);
   std::string_view name;
   if(!kind)name=*reinterpret_cast<const std::string*>(n+HashedString::mString);
   else if(kind==1)name=sdk::field<std::string_view>(n,HashedString::mString);
   return m[type]=material(name);
 }
 std::optional<Gate> gateAt(Pos pos)const{
   return locate(pos,dim,[&](Pos p){return get(p)==Portal;});
 }
 void store(const Gate& g)const{
   auto& book=session.book;
   auto now=ms();
   bool fresh=g!=book.contact||now-book.lastContact>1200;
   if(book.touch(g,now,[&](Pos p){return get(p);}))
      LOG("Paired portals, exit in dimension %d",dim);
   if(fresh)LOG("Captured %dx%d in dimension %d (%lld ms)",g.w,g.h,dim,ms()-now);
 }
 void arrival(V pos)const{
   Pos p{int(floor(pos.x)),int(floor(pos.y)),int(floor(pos.z))};
   std::optional<Gate> best;
   float nearest=16;
   for(int y=-4;y<=2;y++)for(int x=-4;x<=4;x++)for(int z=-4;z<=4;z++){
     Pos q{p.x+x,p.y+y,p.z+z};
     if(get(q)!=Portal)continue;
     auto g=gateAt(q);
     if(!g)continue;
     auto d=g->distance(pos.x,pos.y,pos.z);
     if(d<nearest){nearest=d;best=g;}
   }
   if(best)store(*best);
 }
};
void (*insideOriginal)(PlayerT*,const Pos&);
void insidePortal(PlayerT*p,const Pos&pos){
 insideOriginal(p,pos);
 if(!ready||!enabled||!single(p))return;
 World w(p);
 if(!w.valid())return;
 auto g=w.gateAt(pos);
 if(!g){
   if(!session.reported){LOG("No rectangular portal found at contact (block class %d)",int(w.get(pos)));session.reported=true;}
   return;
 }
 if(menu::preview.value)w.store(*g);
 if(menu::fast.value){
   auto t=sdk::EntityStorageView(p->entityContext()).component<rift::Timer>(0x94211021u);
   if(t&&accelerate(*t))LOG("Reduced portal dwell time");
 }
}
void (*serverTick)(PlayerT*);
void onServer(PlayerT*p){
 serverTick(p);
 if(!ready||!enabled)return;
 bool multiple=false;
 if(!single(p,&multiple)){
   // A changing dimension may briefly report no users. Stop drawing,
   // but preserve the last departure until the destination ticks.
   if(multiple&&session.generation==epoch.load())clearScene();
   else {std::lock_guard lock(displayLock);windows.clear();}
   return;
 }
 World w(p);
 auto& book=session.book;
 auto sv=sdk::field<void*>(p,Actor::mStateVectorComponent);
 std::vector<Window> current;
 if(w.valid()&&sv&&menu::preview.value){
   V pos=sdk::field<V>(sv,0);
   if(std::abs(pos.x)<31000000&&std::abs(pos.z)<31000000&&std::abs(pos.y)<2048){
     if(book.pending&&ms()-session.lastScan>=125){
       session.lastScan=ms();
       w.arrival(pos);
     }
     current=book.visible(pos.x,pos.y,pos.z,menu::distance.value+5,[&](const Gate& g){
        return w.get(g.at(0,0))==Portal&&w.get(g.at(g.w-1,g.h-1))==Portal;
     });
   }
 }
 std::lock_guard lock(displayLock);
 if(session.generation==epoch.load()){
   windows=std::move(current);stamp=ms();
 }
}
void (*worldOriginal)(void*,void*,void*);
void worldPass(void* renderer,void* context,void* view){
 worldOriginal(renderer,context,view);
 if(!ready||!enabled||!renderer||!context||!actor.load()||!menu::preview.value)return;
 std::vector<Window> visible;
 auto now=ms();
 {
   std::lock_guard lock(displayLock);
   if(windows.empty()||now-stamp>1000)return;
   visible=windows;
 }
    auto rp=sdk::field<void*>(renderer,LevelRenderer::mLevelRendererPlayer);
    auto tess=sdk::field<void*>(context,ScreenContext::mTessellator);
    if(!rp || !tess)return;
    auto mat=core::selectionBoxMaterial(rp);
    if(!mat)return;
    V camera=sdk::field<V>(rp,LevelRendererPlayer::mCamPos);

    core::ScopedShaderColor shader(context);
    if(!shader)return;
    auto begin=reinterpret_cast<void(*)(void*,void*,int,int,int)>(base+0xa1ed7d0);
    auto color=reinterpret_cast<void(*)(void*,float,float,float,float)>(base+0xa1edd84);
    auto vertex=reinterpret_cast<void(*)(void*,float,float,float)>(base+0xa1ee020);
    auto submit=reinterpret_cast<void(*)(void*,void*,void*,char*)>(base+0xad31764);
 int budget=14000;
 for(const auto& window:visible){
   const auto& g=window.entry;
   float range=menu::distance.value;
   float dist=std::sqrt(g.distance(camera.x,camera.y,camera.z));
   if(!(dist<range)||budget<350)continue;
   float eyeU=g.alongX?camera.x-g.x:camera.z-g.z,eyeV=camera.y-g.y;
   float eyeN=g.alongX?camera.z-g.z-.5f:g.x+.5f-camera.x;
   float plane=std::copysign(menu::offset.value*.01f,eyeN);
   if(std::abs(eyeN)<std::abs(plane)+.02f)continue;
   float density=menu::quality.value*.5f*std::min(1.f,6.f/std::max(1.f,dist));
   density=std::min(density,std::sqrt(float(std::min(11000,budget))/(g.w*g.h)));
   int nx=std::max(1,int(density*g.w)),ny=std::max(1,int(density*g.h));
   budget-=nx*ny;
   const float du=float(g.w)/nx,dv=float(g.h)/ny;
   const bool glow=menu::tint.value;
   const int tick=int(now/100%1000000);
   auto point=[&](float u,float v){
     if(g.alongX)vertex(tess,u-eyeU,v-eyeV,plane-eyeN);
     else vertex(tess,eyeN-plane,v-eyeV,u-eyeU);
   };
   // Combine consecutive identical pixels (sky, fog) before submitting.
   struct Run{int start,end,y;rift::Color c;};
   std::array<Run,1800> runs;
   int rows=std::max(1,1800/nx);
   for(int start=0;start<ny;start+=rows){
     int stop=std::min(ny,start+rows);
     int count=0;
     for(int j=start;j<stop;j++)for(int i=0;i<nx;i++){
       float u=i*du,v=j*dv;
       auto c=window.pixel(u+du*.5f,v+dv*.5f,eyeU,eyeV,eyeN-plane,tick,glow);
       if(i&&runs[count-1].c==c)runs[count-1].end=i+1;
       else runs[count++]={i,i+1,j,c};
     }
     begin(tess,nullptr,1,count*4,0);
     for(int i=0;i<count;i++){
       auto [startX,endX,y,c]=runs[i];
       float v=y*dv;
       color(tess,((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,1.f);
       float a=startX*du,b=endX*du;
       if(eyeN<0)std::swap(a,b);
       point(a,v);point(b,v);point(b,v+dv);point(a,v+dv);
     }
     alignas(8) char data[OverlayMesh::RenderMeshDataSize]{};
     submit(context,tess,mat,data);
   }
 }
}
int findGame(dl_phdr_info* info,size_t,void* out){
    if(!info->dlpi_name || !std::string_view(info->dlpi_name).ends_with("libminecraftpe.so")) return 0;
    constexpr unsigned char id[]={0xfe,0x42,0xaf,0x05,0x77,0x97,0x17,0x40,0xc9,0x2f,0xf1,0x8c,0xd3,0x29,0x78,0xef,0x42,0x87,0xd8,0x24};
    for(int i=0;i<info->dlpi_phnum;++i){
        auto& h=info->dlpi_phdr[i];
        if(h.p_type!=PT_NOTE) continue;
        auto p=reinterpret_cast<const unsigned char*>(info->dlpi_addr+h.p_vaddr);
        for(size_t j=0;j+36<=h.p_filesz;j+=4){
            if(!memcmp(p+j,"\x04\0\0\0\x14\0\0\0\x03\0\0\0GNU",16) &&
               !memcmp(p+j+16,id,sizeof id)){
                *static_cast<uintptr_t*>(out)=info->dlpi_addr;
                return 1;
            }
        }
    }
    return 2;
}
struct Binding{uintptr_t offset; void* detour; void** original;};
#define BIND(rva,fn,orig) {rva,(void*)fn,(void**)&orig}
Binding bindings[]={
 BIND(0x90d3aec,onClient,clientUpdate),
 BIND(0xed02078,onServer,serverTick),
 BIND(0xf5ad8e0,insidePortal,insideOriginal),
 BIND(0xad69980,worldPass,worldOriginal)};
size_t installed;
void* handles[std::size(bindings)]{};
struct RiftView {
    void removeHooks(){
        ready=false;
        while(installed){
            GlossHookDelete(handles[--installed]);
        }
    }
    bool install(){
        getLocal=(decltype(getLocal))(base+0x90d801c);
        for(auto& h:bindings){
            handles[installed]=GlossHook((void*)(base+h.offset),h.detour,h.original);
            if(!handles[installed]){
                removeHooks();
                __android_log_print(ANDROID_LOG_ERROR,"RiftView","Failed to install portal hooks");
                return false;
            }
            ++installed;
        }
        ready=true;
        __android_log_print(ANDROID_LOG_INFO,"RiftView","RiftView ready");
        return true;
    }
};
RiftView mod;
#include "Lifecycle.inc"
