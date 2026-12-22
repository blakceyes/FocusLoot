#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "Menu.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
using namespace nativefocus;
#define CHECK(x) do { if (!(x)) { \
    std::fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); \
    std::exit(1); } } while (false)

constexpr auto language="Language / 语言";
static bool ascii(const std::string& text) {
    return std::all_of(text.begin(),text.end(),[](unsigned char ch){ return ch<128; });
}

struct Host {
    enum Kind { Header,Info,Toggle,Number,List };
    struct Row {
        Kind kind{};
        std::string label,help,key;
        std::vector<std::string> options;
        int32_t value{};
        KeroIntFn fn{};
        void* user{};
        bool visible=true;
        void change(int n) {
            CHECK(fn && user);
            value=n;
            fn(user,n);
        }
    };
    std::vector<Row> rows;
    unsigned pages=0,subscriptions=0,limit=20;
    KeroEventFn event{};
    KeroTextFn info{};
    void* eventUser{};
    void* infoUser{};
    static Host& get(void* c) {return *static_cast<Host*>(c);}
    KeroItem add(KeroMenu page,Kind kind,const char* name,const char* help="",
                 int32_t value=0,KeroIntFn fn=nullptr,void* user=nullptr) {
        CHECK(page==1 && name && help);
        if (kind!=Header && kind!=Info) CHECK(fn && user);
        if (rows.size()>=limit) return 0;
        rows.push_back({kind,name,help,{},{},value,fn,user});
        return KeroItem(rows.size());
    }
    Row& item(KeroItem id) {
        CHECK(id && id<=rows.size());
        return rows[id-1];
    }
    Row& find(const char* name,bool saved=false) {
        for (auto& r:rows)
            if (saved ? r.key==name : r.visible && r.label==name) return r;
        std::fprintf(stderr,"Missing %s: %s\n",saved?"saved key":"visible row",name);
        std::exit(1);
    }
    Row& saved(const char* key) {return find(key,true);}
    std::string status() {
        char text[128]{};
        CHECK(info && infoUser);
        info(infoUser,text,sizeof(text));
        CHECK(*text);
        return text;
    }
    KeroseneApiV1 table() {
        KeroseneApiV1 api{};
        api.size=sizeof(api);
        api.abi_major=1;
        api.abi_minor=3;
        api.context=this;
        api.get_state=[](void*) -> uint32_t {return KEROSENE_STATE_CLEAN_MODE;};
        api.menu_create=[](void* c,const char* page) -> KeroMenu {
            CHECK(!std::strcmp(page,"FocusLoot · 专注拾取"));
            return ++get(c).pages;
        };
        api.add_header=[](void* c,KeroMenu p,const char* name) {
            return get(c).add(p,Header,name);
        };
        api.add_toggle=[](void* c,KeroMenu p,const char* name,const char* help,int32_t v,KeroIntFn fn,void* user) {
            return get(c).add(p,Toggle,name,help,v,fn,user);
        };
        api.add_info=[](void* c,KeroMenu p,const char* name,const char* help,KeroTextFn fn,void* user) {
            get(c).info=fn;
            get(c).infoUser=user;
            return get(c).add(p,Info,name,help);
        };
        api.add_int=[](void* c,KeroMenu p,const char* name,const char* help,int32_t v,
                       int32_t lo,int32_t hi,int32_t step,const char*,KeroIntFn fn,void* user) {
            CHECK(lo<=v && v<=hi && step>0);
            if (!std::strcmp(name,"显示范围")) CHECK(lo==5 && hi==1000 && step==5);
            return get(c).add(p,Number,name,help,v,fn,user);
        };
        api.add_list=[](void* c,KeroMenu p,const char* name,const char* help,const char* const* values,
                        uint32_t n,int32_t initial,KeroIntFn fn,void* user) {
            CHECK(values && initial>=0 && uint32_t(initial)<n);
            auto id=get(c).add(p,List,name,help,initial,fn,user);
            if (id) get(c).item(id).options.assign(values,values+n);
            return id;
        };
        api.item_set_saved=[](void* c,KeroItem id,int32_t saved) -> int32_t {
            auto& r=get(c).item(id);
            CHECK(saved==1 && id==get(c).rows.size() && r.fn && r.key.empty());
            r.key=r.label; // Kerosene captures the key before any relabeling.
            return KEROSENE_OK;
        };
        api.item_set_label=[](void* c,KeroItem id,const char* text) -> int32_t {
            get(c).item(id).label=text;
            return KEROSENE_OK;
        };
        api.item_set_description=[](void* c,KeroItem id,const char* text) -> int32_t {
            get(c).item(id).help=text;
            return KEROSENE_OK;
        };
        api.item_set_visible=[](void* c,KeroItem id,int32_t visible) -> int32_t {
            get(c).item(id).visible=visible!=0;
            return KEROSENE_OK;
        };
        api.item_set_list=[](void* c,KeroItem id,int32_t index) -> int32_t {
            auto& r=get(c).item(id);
            CHECK(index>=0 && size_t(index)<r.options.size());
            r.value=index; // A setter does not fire the user callback.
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

    void checkPage(bool chinese,int shape) {
        CHECK(pages==1 && rows.size()==17 && subscriptions==2);
        CHECK(find(language).key==language);
        CHECK((find(language).options==std::vector<std::string>{"Auto (Kerosene)","English","简体中文"}));
        unsigned visible=0,savedCount=0;
        for (auto& r:rows) {
            if (!r.key.empty()) ++savedCount;
            if (!r.visible) continue;
            ++visible;
            if (r.label==language) continue;
            CHECK(!r.label.empty() && ascii(r.label)!=chinese);
            if (r.kind!=Header) CHECK(!r.help.empty() && ascii(r.help)!=chinese);
            if (chinese && r.fn) CHECK(r.key==r.label);
        }
        CHECK(visible==16 && savedCount==13);
        for (auto key:{"启用增强","原生轮廓强度","屏幕标记","显示范围","标记形状","显示距离","不透明度",
                       "显示上限","现金与密码","药物","保险箱","重要物品"}) CHECK(saved(key).fn);
        auto& zh=saved("标记形状");
        CHECK(zh.visible==chinese && zh.value==shape);
        CHECK((zh.options==std::vector<std::string>{"四角框","菱形"}));
        if (chinese) {
            CHECK(find("当前状态").kind==Info);
            CHECK(find("厚墙辅助").kind==Header && find("物品类别").kind==Header);
        } else {
            auto& en=find("Marker shape");
            CHECK(en.key.empty() && en.value==shape);
            CHECK((en.options==std::vector<std::string>{"Corner brackets","Diamond"}));
            CHECK(find("Display range").key=="显示范围" && find("Show distance").key=="显示距离");
            CHECK(find("Cash and codes").key=="现金与密码" && find("Drugs").key=="药物");
            CHECK(find("Safes and lockboxes").key=="保险箱" && find("Important items").key=="重要物品");
        }
    }
};

int main() {
    Defaults ini;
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
    api.item_set_description=nullptr;
    CHECK(menu.attach(&api,ini)==KEROSENE_UNSUPPORTED_ABI);
    api=host.table();
    CHECK(menu.attach(&api,ini)==KEROSENE_OK);
    CHECK(menu.clean && menu.on() && !menu.chinese && host.find(language).value==0);
    host.checkPage(false,0);
    CHECK(!host.find("Show distance").value && host.find("Display range").value==60);

    host.find("Display range").change(1000);
    CHECK(menu.appearance().radius==1000);
    host.find("Display range").change(1005);
    CHECK(menu.appearance().radius==1000);
    host.find("Display range").change(0);
    CHECK(menu.appearance().radius==5);

    // Old saved callbacks arrive after init, even for the hidden Chinese shape list.
    host.saved("现金与密码").change(0);
    host.saved("药物").change(0);
    host.saved("显示范围").change(45);
    host.saved("标记形状").change(1);
    host.saved("不透明度").change(65);
    host.saved("显示距离").change(1);
    host.saved("原生轮廓强度").change(0);
    CHECK(menu.appearance().diamond);
    host.checkPage(false,1);
    host.saved(language).change(2);
    CHECK(menu.chinese);
    host.checkPage(true,1);
    host.find("标记形状").change(0);
    CHECK(!menu.appearance().diamond);
    host.find(language).change(1);
    host.checkPage(false,0);
    host.find("Marker shape").change(1);
    CHECK(host.saved("标记形状").value==1);

    auto checkStatus=[&](const char* zh) {
        CHECK(!menu.chinese && ascii(host.status()));
        host.find(language).change(2);
        CHECK(menu.chinese && host.status()==zh);
        host.find(language).change(0);
        CHECK(!menu.chinese && ascii(host.status()));
    };
    checkStatus("未就绪");
    menu.ready=true;
    checkStatus("等待专注");
    menu.active=true;
    checkStatus("纯净模式");
    KeroCleanModeV1 clean{0};
    KeroEventV1 event{sizeof(KeroEventV1),KEROSENE_EVENT_CLEAN_MODE_CHANGED,0,&clean,sizeof(clean)};
    host.event(host.eventUser,&event);
    CHECK(!menu.clean);
    menu.drawn=4;
    checkStatus("显示 4 个");
    CHECK(host.status()=="Markers: 4");
    host.saved("启用增强").change(0);
    checkStatus("已关闭");
    CHECK(!menu.on());
    host.saved("启用增强").change(1);
    CHECK(menu.on());
    host.checkPage(false,1);
    const auto opt=menu.options();
    const auto hud=menu.appearance();
    CHECK(!opt.cash && !opt.drugs && opt.boxes && opt.important && opt.intensity==0);
    CHECK(hud.radius==45 && hud.diamond && hud.opacity==65 && hud.distance);
    host.saved("屏幕标记").change(0);
    CHECK(!menu.assist);
    checkStatus("标记已关");
    event.type=KEROSENE_EVENT_EFFECTS_OFF;
    host.event(host.eventUser,&event);
    checkStatus("临时原版");
    CHECK(!menu.on());
    menu.stop();
    menu.standalone(ini,false);
    CHECK(!menu.running());

    Host fresh;
    api=fresh.table();
    ini.hostChinese=true;
    ini.diamond=1;
    CHECK(menu.attach(&api,ini)==KEROSENE_OK && menu.on() && menu.assist && menu.cash);
    CHECK(menu.chinese && fresh.find(language).value==0);
    fresh.checkPage(true,1);
    fresh.saved(language).change(1);
    CHECK(!menu.chinese);
    fresh.checkPage(false,1);
    fresh.find(language).change(0);
    CHECK(menu.chinese);
    fresh.checkPage(true,1);
    menu.stop();
    for (int choice:{1,99}) {
        Host configured;
        api=configured.table();
        ini.language=choice;
        CHECK(menu.attach(&api,ini)==KEROSENE_OK);
        CHECK(configured.find(language).value==(choice==1 ? 1 : 0));
        CHECK(menu.chinese==(choice!=1));
        configured.checkPage(menu.chinese,1);
        menu.stop();
    }
    Host limited;
    limited.limit=2;
    api=limited.table();
    CHECK(menu.attach(&api,ini)==KEROSENE_LIMIT && !menu.running());

    Menu noHost;
    ini=Defaults{};
    ini.radius=10000;
    ini.limit=-42;
    ini.opacity=-1;
    ini.strength=500;
    noHost.standalone(ini,false);
    CHECK(noHost.on() && noHost.radius==1000 && noHost.limit==1 && noHost.opacity==10);
    CHECK(noHost.options().intensity==1 && !noHost.chinese);
    const std::string resumed=noHost.toggleNotice();
    noHost.bypass=true;
    CHECK(resumed.find("FocusLoot")!=std::string::npos && resumed!=noHost.toggleNotice());
    Menu chinese;
    ini.language=2;
    chinese.standalone(ini,false);
    CHECK(chinese.chinese && std::strstr(chinese.toggleNotice(),"恢复增强"));
    chinese.bypass=true;
    CHECK(std::strstr(chinese.toggleNotice(),"临时原版"));

    auto checkLang=[](const char* text,bool expected) {
        // The Windows CRT tmpfile() may require write access to the drive root.
        wchar_t dir[MAX_PATH]{},path[MAX_PATH]{};
        const auto n=GetTempPathW(MAX_PATH,dir);
        CHECK(n && n<MAX_PATH && GetTempFileNameW(dir,L"flt",0,path));
        std::FILE* f=::_wfopen(path,L"w+bD");
        CHECK(f);
        CHECK(std::fwrite(text,1,std::strlen(text),f)==std::strlen(text));
        std::rewind(f);
        CHECK(readHostLanguage(f)==expected);
        std::fclose(f);
    };
    CHECK(!readHostLanguage(nullptr));
    checkLang("\xEF\xBB\xBF# comment\nlanguage = zh-CN \r\n",true);
    checkLang("language=zh-CN\nlanguage=en-US\n",false);
    checkLang("other=1\n",false);
    std::string longLine="padding=";
    longLine.append(2000,'x');
    longLine+="\nlanguage=zh-CN\n";
    checkLang(longLine.c_str(),true);
    std::puts("PASS Kerosene mock: ABI, languages, legacy settings, shape sync, status, lifecycle and standalone");
}
