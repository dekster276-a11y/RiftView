#pragma once
#include <pl/ModMenu.hpp>
#include <atomic>
#include <charconv>
#include <string_view>
namespace menu {
using namespace pl::modmenu;
inline constexpr auto id="riftview";
struct Setting{
 const char* key;
 const char* title;
 int initial,lo,hi;
 std::atomic<int> value{initial};
 bool toggle()const{return hi==1;}
 std::string text(int v)const{return toggle()?(v?"true":"false"):std::to_string(v);}
 bool change(std::string_view s){
    if(toggle()){
       if(s=="true"||s=="1")value=1;
       else if(s=="false"||s=="0")value=0;
       else return false;
    }else{
       int v=0;
       auto r=std::from_chars(s.data(),s.data()+s.size(),v);
       if(r.ec!=std::errc{}||r.ptr!=s.data()+s.size()||v<lo||v>hi)return false;
       value=v;
    }
    return true;
 }
};
inline Setting preview{"preview","Portal Preview",1,0,1},
 fast{"fast","Fast Travel",1,0,1},
 quality{"quality","Preview Detail",70,35,110},
 distance{"distance","View Distance (blocks)",20,5,30},
 offset{"offset","Preview Offset (cm)",15,5,50},
 tint{"tint","Frame Glow",1,0,1};
inline Setting* controls[]={&preview,&fast,&quality,&distance,&offset,&tint};
inline bool update(std::string_view key,std::string_view v){
 for(auto s:controls)if(key==s->key)return s->change(v);
 return false;
}
inline std::string schema(){
 ConfigSchemaBuilder builder;
 builder.defaultCategory("portals").category("portals","Portals","Travel through a portal once to unlock its preview.");
 for(auto s:controls){
   ConfigNodeV2 n;
   n.id=n.key=s->key;n.category="portals";n.title=s->title;
   n.type=s->toggle()?ConfigControlTypeV2::Toggle:ConfigControlTypeV2::SliderInt;
   n.defaultValue=s->text(s->initial);n.currentValue=s->text(s->value);
   if(!s->toggle()){n.minValue=std::to_string(s->lo);n.maxValue=std::to_string(s->hi);n.step="5";}
   builder.node(n);
 }
 return builder.toJson();
}
inline ModuleInfo info(std::string owner){
 ModuleInfo m{};
 m.moduleId=id;m.modId=owner;m.displayName="RiftView";
 m.description="Preview Nether portals in single-player worlds.";
 m.hideInHudEditor=true;m.defaultEnabled=false;
 for(auto s:controls)m.configs.push_back({s->key,s->title,s->toggle()?ConfigType::Toggle:ConfigType::SliderInt,
   s->text(s->initial),s->toggle()?"":std::to_string(s->lo),s->toggle()?"":std::to_string(s->hi),""});
 return m;
}
}
