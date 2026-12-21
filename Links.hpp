#pragma once
#include "Rift.hpp"
namespace rift {
// Owned solely by the integrated world thread. Never retain block source pointers.
struct Links{
 int dim=-1;
 long long lastContact=0,deadline=0;
 std::optional<Gate> contact,pending;
 std::map<Gate,std::shared_ptr<const Volume>> pictures;
 std::map<Gate,Gate> links;
 std::deque<Gate> order;

 void enter(int d,long long now){
   if(dim!=d){
     pending.reset();
     if(d>=0&&d<=1&&contact&&contact->dim!=d&&now-lastContact<30000){
       pending=contact;deadline=now+12000;
     }
     contact.reset();dim=d;
   }
   if(now>deadline)pending.reset();
 }
 template<class Fetch> bool touch(const Gate& g,long long now,Fetch fetch){
   bool fresh=g!=contact||now-lastContact>1200;
   contact=g;lastContact=now;
   if(!fresh&&!pending)return false;
   auto pic=std::make_shared<Volume>();
   pic->gate=g;pic->capture(fetch);
   pictures[g]=pic;
   std::erase(order,g);order.push_back(g);
   if(order.size()>32){
     Gate oldest=order.front();order.pop_front();
     pictures.erase(oldest);
     std::erase_if(links,[&](auto& p){return p.first==oldest||p.second==oldest;});
   }
   if(pending&&pending->dim!=dim&&pictures.contains(*pending)){
     links[*pending]=g;links[g]=*pending;
     pending.reset();
     return true;
   }
   return false;
 }
 template<class Check> std::vector<Window> visible(float x,float y,float z,float range,Check valid)const{
   std::vector<Window> ret;
   for(auto& [a,b]:links)
     if(a.dim==dim&&a.distance(x,y,z)<=range*range&&valid(a)&&pictures.contains(b))
        ret.push_back({a,pictures.at(b)});
   std::sort(ret.begin(),ret.end(),[&](auto& a,auto& b){
     return a.entry.distance(x,y,z)<b.entry.distance(x,y,z);
   });
   if(ret.size()>3)ret.resize(3);
   return ret;
 }
};
}
