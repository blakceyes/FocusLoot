#include "Menu.h"
#include <cstdlib>
using namespace nativefocus;
#define CHECK(x) do { if (!(x)) { \
    std::fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); \
    std::exit(1); } } while (false)
struct Host {
    struct Row {
        const char* label{};
        int32_t value{};
        KeroIntFn fn{};
        void* user{};
        bool saved=false;
    } rows[20]{};
    unsigned count=0,subscriptions=0,limit=20;
    KeroEventFn event{};
    KeroTextFn info{};
    void* eventUser{};
    void* infoUser{};
    char text[128]{};
    static Host& get(void* c) {return *static_cast<Host*>(c);}
    static KeroItem add(void* c,KeroMenu page,const char* name,const char* help,
                        int32_t value,KeroIntFn fn,void* user) {
        auto& h=get(c);
        CHECK(page==1 && help && fn && user);
        if (h.count>=h.limit) return 0;
        h.rows[h.count++]={name,value,fn,user,false};
        return h.count;
    }
    Row& find(const char* label) {
        for (unsigned i=0;i<count;++i)
            if (!std::strcmp(rows[i].label,label)) return rows[i];
        std::exit(1);
    }
    void change(const char* label,int n) {
        auto& r=find(label);
        r.fn(r.user,n);
    }
    const char* status() {
        info(infoUser,text,sizeof(text));
        return text;
    }
    KeroseneApiV1 table() {
        KeroseneApiV1 api{};
        api.size=sizeof(api);
        api.abi_major=1;
        api.abi_minor=3;
        api.context=this;
        api.get_state=[](void*) -> uint32_t {return KEROSENE_STATE_CLEAN_MODE;};
        api.menu_create=[](void*,const char* page) -> KeroMenu {
            CHECK(!std::strcmp(page,"FocusLoot · 专注拾取"));return 1;
        };
        api.add_header=[](void*,KeroMenu,const char*) -> KeroItem {return 100;};
        api.add_toggle=add;
        api.add_info=[](void* c,KeroMenu,const char*,const char*,KeroTextFn fn,void* user) -> KeroItem {
            get(c).info=fn;
            get(c).infoUser=user;
            return 101;
        };
        api.add_int=[](void* c,KeroMenu p,const char* name,const char* help,int32_t v,
                       int32_t lo,int32_t hi,int32_t step,const char*,KeroIntFn fn,void* user) {
            CHECK(lo<=v && v<=hi && step>0);
            return add(c,p,name,help,v,fn,user);
        };
        api.add_list=[](void* c,KeroMenu p,const char* name,const char* help,const char* const* values,
                        uint32_t n,int32_t initial,KeroIntFn fn,void* user) {
            CHECK(n==2 && initial==0 && !std::strcmp(values[1],"菱形"));
            return add(c,p,name,help,initial,fn,user);
        };
        api.item_set_saved=[](void* c,KeroItem id,int32_t saved) -> int32_t {
            CHECK(saved==1 && id==get(c).count);
            get(c).rows[id-1].saved=true;
            return KEROSENE_OK;
        };
        api.subscribe=[](void* c,uint32_t type,KeroEventFn fn,void* user) -> int32_t {
            CHECK(type==KEROSENE_EVENT_EFFECTS_OFF || type==KEROSENE_EVENT_CLEAN_MODE_CHANGED);
            get(c).event=fn;
            get(c).eventUser=user;
            return ++get(c).subscriptions;
        };
        return api;
    }
};
int main() {
    Defaults ini;
    ini.radius=60;
    Menu menu;
    menu.standalone(ini,true);
    CHECK(!menu.running());
    Host host;
    auto api=host.table();
    CHECK(menu.attach(nullptr,ini)==KEROSENE_UNSUPPORTED_ABI);
    api.size=offsetof(KeroseneApiV1,item_set_saved);
    CHECK(menu.attach(&api,ini)==KEROSENE_UNSUPPORTED_ABI);
    api=host.table();
    api.abi_major=2;
    CHECK(menu.attach(&api,ini)==KEROSENE_UNSUPPORTED_ABI);
    api=host.table();
    CHECK(menu.attach(&api,ini)==KEROSENE_OK);
    CHECK(menu.clean && menu.on() && host.count==12 && host.subscriptions==2);
    for (unsigned i=0;i<host.count;++i) CHECK(host.rows[i].saved);
    CHECK(!host.find("显示距离").value && host.find("显示范围").value==60);
    KeroCleanModeV1 clean{0};
    KeroEventV1 event{sizeof(KeroEventV1),KEROSENE_EVENT_CLEAN_MODE_CHANGED,0,&clean,sizeof(clean)};
    host.event(host.eventUser,&event);
    CHECK(!menu.clean);
    menu.ready=true;
    menu.active=true;
    menu.drawn=4;
    CHECK(!std::strcmp(host.status(),"显示 4 个"));
    host.change("启用增强",0);
    CHECK(!menu.on());
    host.change("启用增强",1);
    CHECK(menu.on());
    // Simulate the saved callbacks, which arrive after initialization.
    host.change("现金与密码",0);
    host.change("药物",0);
    host.change("显示范围",45);
    host.change("标记形状",1);
    host.change("不透明度",65);
    host.change("显示距离",1);
    host.change("原生轮廓强度",0);
    const auto opt=menu.options();
    const auto hud=menu.appearance();
    CHECK(!opt.cash && !opt.drugs && opt.boxes && opt.important && opt.intensity==0);
    CHECK(hud.radius==45 && hud.diamond && hud.opacity==65 && hud.distance);
    host.change("屏幕标记",0);
    CHECK(!menu.assist);
    event.type=KEROSENE_EVENT_EFFECTS_OFF;
    host.event(host.eventUser,&event);
    CHECK(!menu.on() && !std::strcmp(host.status(),"临时原版"));
    menu.stop();
    menu.standalone(ini,false);
    CHECK(!menu.running());
    Host fresh;
    api=fresh.table();
    CHECK(menu.attach(&api,ini)==KEROSENE_OK && menu.on() && menu.assist && menu.cash);
    menu.stop();
    Host limited;
    limited.limit=2;
    api=limited.table();
    CHECK(menu.attach(&api,ini)==KEROSENE_LIMIT && !menu.running());
    Menu noHost;
    ini.radius=10000;
    ini.limit=-42;
    ini.opacity=-1;
    ini.strength=500;
    noHost.standalone(ini,false);
    CHECK(noHost.on() && noHost.radius==120 && noHost.limit==1 && noHost.opacity==10);
    CHECK(noHost.options().intensity==1);
    std::puts("PASS Kerosene mock: ABI, defaults, persistence callbacks, all-off, clean mode, stop/re-enable, API limits and standalone");
}
