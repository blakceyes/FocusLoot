#pragma once
#include <atomic>
#include "Hud.h"
#include "kerosene/kerosene_addon.h"

namespace nativefocus {
struct Defaults {
    int enabled=1,assist=1,strength=50,radius=60,limit=12,opacity=90,diamond=0,distance=0;
    int cash=1,drugs=1,safes=1,important=1;
};
struct Menu {
    using Value=std::atomic<int32_t>;
    Value enabled{1},assist{1},strength{50},radius{60},limit{12},opacity{90},diamond{},distance{};
    Value cash{1},drugs{1},safes{1},important{1};
    std::atomic<bool> bypass{},clean{},ready{},active{};
    std::atomic<unsigned> drawn{};
    enum class Mode { Pending,Standalone,Hosted,Stopped };
    std::atomic<Mode> mode{Mode::Pending};
    bool running() const {
        auto state=mode.load();
        return state==Mode::Standalone || state==Mode::Hosted;
    }
    bool on() const { return running() && enabled && !bypass; }
    Options options() const {
        return {cash!=0,drugs!=0,safes!=0,important!=0,
                std::clamp(int(strength),0,100)*.01f};
    }
    Appearance appearance() const {
        return {std::clamp(int(radius),5,120),std::clamp(int(limit),1,int(maxDrawn)),
                std::clamp(int(opacity),10,100),diamond!=0,distance!=0};
    }
    void load(const Defaults& d) {
        enabled=d.enabled!=0; assist=d.assist!=0; strength=std::clamp(d.strength,0,100);
        radius=std::clamp(d.radius,5,120); limit=std::clamp(d.limit,1,int(maxDrawn));
        opacity=std::clamp(d.opacity,10,100); diamond=d.diamond!=0; distance=d.distance!=0;
        cash=d.cash!=0; drugs=d.drugs!=0; safes=d.safes!=0; important=d.important!=0;
        bypass=false;
        clean=false;
    }
    // A Kerosene install with addons disabled must stay off. A plain
    // ViceHook install gets standalone defaults. Either fiber may start first.
    void standalone(const Defaults& d,bool hasHost) {
        if (!hasHost && mode.load()==Mode::Pending) {
            load(d);
            mode=Mode::Standalone;
        }
    }
    void stop() {
        mode=Mode::Stopped;
        drawn=0;
    }
    static void KEROSENE_CALL setValue(void* user,int32_t value) {
        static_cast<Value*>(user)->store(value);
    }
    static void KEROSENE_CALL setEnabled(void* user,int32_t value) {
        auto& m=*static_cast<Menu*>(user);
        m.enabled=value!=0;
        m.bypass=false;
    }
    static void KEROSENE_CALL status(void* user,char* out,uint32_t size) {
        auto& m=*static_cast<Menu*>(user);
        if (!out || !size) return;
        const char* label=!m.ready ? "未就绪" : !m.enabled ? "已关闭" : m.bypass ? "临时原版" :
                          !m.active ? "等待专注" : m.clean ? "纯净模式" : !m.assist ? "标记已关" : nullptr;
        if (label) std::snprintf(out,size,"%s",label);
        else std::snprintf(out,size,"显示 %u 个",m.drawn.load());
    }
    static void KEROSENE_CALL event(void* user,const KeroEventV1* e) {
        auto& m=*static_cast<Menu*>(user);
        if (!e || e->size<sizeof(*e)) return;
        if (e->type==KEROSENE_EVENT_EFFECTS_OFF) m.bypass=true;
        if (e->type==KEROSENE_EVENT_CLEAN_MODE_CHANGED && e->data &&
            e->data_size>=sizeof(KeroCleanModeV1))
            m.clean=static_cast<const KeroCleanModeV1*>(e->data)->on!=0;
    }
    // UI fiber: keep only our own storage after this returns. No calls into
    // Kerosene from an engine callback, script loop, unload or DllMain.
    int32_t attach(const KeroseneApiV1* api,const Defaults& d) {
        stop();
        if (!api || !KEROSENE_API_HAS(api,item_set_saved) ||
            api->abi_major!=KEROSENE_ADDON_ABI_MAJOR || api->abi_minor<1 ||
            !api->menu_create || !api->add_header || !api->add_info || !api->add_toggle ||
            !api->add_int || !api->add_list || !api->get_state || !api->item_set_saved ||
            !api->subscribe) return KEROSENE_UNSUPPORTED_ABI;
        load(d);
        void* c=api->context;
        clean=(api->get_state(c)&KEROSENE_STATE_CLEAN_MODE)!=0;
        const auto page=api->menu_create(c,"FocusLoot · 专注拾取");
        if (!page) return KEROSENE_LIMIT;
        auto saved=[&](KeroItem id) {
            return id && api->item_set_saved(c,id,1)==KEROSENE_OK;
        };
        auto toggle=[&](const char* name,const char* desc,Value& v) {
            return saved(api->add_toggle(c,page,name,desc,v,setValue,&v));
        };
        auto number=[&](const char* name,const char* desc,Value& v,int lo,int hi,int step,const char* fmt) {
            return saved(api->add_int(c,page,name,desc,v,lo,hi,step,fmt,setValue,&v));
        };
        static const char* const shapes[]={"四角框","菱形"};
        if (!api->add_info(c,page,"当前状态","按 End 临时切回原版，再按一次恢复。",status,this) ||
            !saved(api->add_toggle(c,page,"启用增强","仅在原版专注中生效。重新开启可解除临时原版。",enabled,setEnabled,this)) ||
            !number("原生轮廓强度","只增强原本遮挡强度为零的目标。设为零可单用屏幕标记。",strength,0,100,5,"%d%%") ||
            !api->add_header(c,page,"厚墙辅助") ||
            !toggle("屏幕标记","隔墙标出原版已识别的物品，关闭可单看原生轮廓。",assist) ||
            !number("显示范围","只限制屏幕标记，无法扩大原版识别范围。",radius,5,120,5,"%d m") ||
            !saved(api->add_list(c,page,"标记形状","固定在物品位置，不移动避让。",shapes,2,diamond,setValue,&diamond)) ||
            !toggle("显示距离","在标记下方显示整数米数。密集时文字可能重叠。",distance) ||
            !number("不透明度","数值越小，屏幕标记越淡。",opacity,10,100,5,"%d%%") ||
            !number("显示上限","优先显示附近物品。",limit,1,maxDrawn,1,"%d") ||
            !api->add_header(c,page,"物品类别") ||
            !toggle("现金与密码","浅绿。现金和密码使用同一组原版高亮。",cash) ||
            !toggle("药物","紫色。按原版高亮及模型判断，无法确认每件物品的售价。",drugs) ||
            !toggle("保险箱","金色。包含原版高亮的保险箱和锁箱模型。",safes) ||
            !toggle("重要物品","天蓝。包含收藏品、宝藏、珠宝和其他线索。",important) ||
            api->subscribe(c,KEROSENE_EVENT_EFFECTS_OFF,event,this)<=0 ||
            api->subscribe(c,KEROSENE_EVENT_CLEAN_MODE_CHANGED,event,this)<=0)
            return KEROSENE_LIMIT;
        mode=Mode::Hosted;
        return KEROSENE_OK;
    }
};
} // namespace nativefocus
