// Look up the installed preloader's Android libc++ ABI at load time.
struct RiftModule{
 void* handle{};
 decltype(&pl::modmenu::unregisterModule) remove{};
 decltype(&pl::modmenu::setConfigSchemaJson) publish{};
 bool registered=false;
 bool load(pl::mod::ModContext& ctx){
   handle=dlopen("libpreloader.so",RTLD_NOW|RTLD_NOLOAD);
   if(!handle)dl_iterate_phdr([](dl_phdr_info* i,size_t,void* out){
      if(i->dlpi_name&&std::string_view(i->dlpi_name).ends_with("/libpreloader.so")){
         auto h=dlopen(i->dlpi_name,RTLD_NOW|RTLD_NOLOAD);
         if(h){*static_cast<void**>(out)=h;return 1;}
      }
      return 0;
   },&handle);
   auto sym=[this](const char* n){return dlsym(handle?handle:RTLD_DEFAULT,n);};
   auto add=reinterpret_cast<decltype(&pl::modmenu::registerModule)>(sym("_ZN2pl7modmenu14registerModuleERKNS0_10ModuleInfoE"));
   remove=reinterpret_cast<decltype(remove)>(sym("_ZN2pl7modmenu16unregisterModuleENSt6__ndk117basic_string_viewIcNS1_11char_traitsIcEEEE"));
   publish=reinterpret_cast<decltype(publish)>(sym("_ZN2pl7modmenu19setConfigSchemaJsonENSt6__ndk117basic_string_viewIcNS1_11char_traitsIcEEEES5_"));
   syncEnabled=reinterpret_cast<decltype(syncEnabled)>(sym("_ZN2pl7modmenu16setModuleEnabledENSt6__ndk117basic_string_viewIcNS1_11char_traitsIcEEEEb"));
   if(!add||!remove||!syncEnabled){LOG("Mod Menu unavailable");return false;}
   auto m=menu::info(ctx.id());
   m.onToggle=[](auto,bool on){
     
     enabled=on;
     if(!on)clearScene();
     LOG("Module %s",on?"on":"off");
   };
   m.onConfigChanged=[this](auto id,auto key,auto value){
      if(menu::update(key,value)&&publish)publish(id,menu::schema());
   };
   registered=add(m);
   if(registered&&publish&&!publish(menu::id,menu::schema()))LOG("Using legacy menu settings");
   LOG("Module registered: %d",registered);
   return registered;
 }
 bool enable(){
   if(ready)return true;
   if(dl_iterate_phdr(findGame,&base)!=1){LOG("Minecraft 1.26.71.01 required");return false;}
   return mod.install();
 }
 bool disable(){
   mod.removeHooks();clearScene();
   return true;
 }
 bool unload(){
   disable();
   if(registered)remove(menu::id);
   registered=false;enabled=false;
   if(handle)dlclose(handle);
   handle=nullptr;return true;
 }
};
}
PL_REGISTER_MOD(RiftModule, RiftModule{})
