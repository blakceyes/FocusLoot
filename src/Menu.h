#pragma once
#include <atomic>
#include "Hud.h"
#include "Language.h"
#include "kerosene/kerosene_addon.h"

namespace nativefocus {
struct Defaults {
    int enabled=1,assist=1,strength=50,radius=60,limit=12,opacity=90,diamond=0,distance=0;
    int cash=1,drugs=1,safes=1,important=1;
    int language=Automatic;
    bool hostChinese=false;
    bool layers=false;
    bool wallQuery=true;
};
struct Menu {
    using Value=std::atomic<int32_t>;
    Value enabled{1},assist{1},strength{50},radius{60},limit{12},opacity{90},diamond{},distance{};
    Value cash{1},drugs{1},safes{1},important{1};
    std::atomic<bool> bypass{},clean{},ready{},active{};
    std::atomic<unsigned> drawn{};
    std::atomic<bool> chinese{};
    // The remaining UI state is used only on Kerosene's menu fiber.
    bool hostChinese=false;
    const KeroseneApiV1* host=nullptr;
    struct Text {
        const char *zh,*en,*helpZh,*helpEn;
    };
    enum Row { State,Lang,Enable,Strength,ThroughWalls,Markers,Radius,Shape,Distance,
               Opacity,Limit,Categories,Cash,Drugs,Safes,Important,RowCount };
    static constexpr Text copy[]={
        {"当前状态","Focus status","按 End 临时切回原版，再按一次恢复。",
         "Press End to switch to the original view. Press it again to restore FocusLoot."},
        {"Language / 语言","Language / 语言","自动跟随 Kerosene。选定语言立即生效，不影响主菜单。",
         "Auto follows Kerosene. Select a language to change only FocusLoot immediately."},
        {"启用增强","Enable FocusLoot","仅在原版专注中生效。重新开启可解除临时原版。",
         "Enhance Focus Mode only. Turn this back on to leave the original view."},
        {"原生轮廓强度","Outline strength","只增强被完全遮挡的原版轮廓。设为零可单用屏幕标记。",
         "Boost fully obscured outlines. Set to zero to use only HUD markers."},
        {"厚墙辅助","Through-wall markers","",""},
        {"屏幕标记","HUD markers","隔墙标出物品，关闭后只增强原生轮廓并停止近距离查询。",
         "Mark items through walls. Turn off to stop local queries and show only outlines."},
        {"显示范围","Display range","只限制屏幕标记，无法扩大原版识别范围。",
         "Limit how far away markers appear. This does not extend the game's detection range."},
        {"标记形状","Marker shape","标记固定在物品位置，不会为避免重叠而移动。",
         "Choose corner brackets or a diamond. Markers stay anchored to each item."},
        {"显示距离","Show distance","在标记下方显示整数米数。密集时文字可能重叠。",
         "Show the distance in meters. Labels may overlap when items are close together."},
        {"不透明度","Marker opacity","数值越小，屏幕标记越淡。",
         "Lower values make markers more transparent."},
        {"显示上限","Marker limit","优先显示附近物品。",
         "Set the maximum number of markers. Closer items take priority."},
        {"物品类别","Loot categories","",""},
        {"现金与密码","Cash and codes","浅绿。现金和密码使用同一组原版高亮。",
         "Light green. The game groups cash and codes together."},
        {"药物","Drugs","紫色。按原版高亮及模型判断，无法确认每件物品能否出售。",
         "Purple. Matches game highlights and item models. Some items may not be sellable."},
        {"保险箱","Safes and lockboxes","金色。包含原版高亮的保险箱和锁箱模型。",
         "Gold. Includes safes and lockboxes highlighted by the game."},
        {"重要物品","Important items","天蓝。包含收藏品、宝藏、珠宝和其他线索。",
         "Sky blue. Includes collectibles, treasure, jewelry and clues."}
    };
    static_assert(std::size(copy)==RowCount);
    KeroItem rows[RowCount]{},englishShape{};
    const char* toggleNotice() const {
        if (chinese) return bypass?"专注拾取 · 临时原版":"专注拾取 · 恢复增强";
        return bypass?"FocusLoot - Original view":"FocusLoot - Enhancements restored";
    }
    bool translate(bool zh) {
        void* c=host->context;
        for (unsigned i=0;i<RowCount;++i) {
            if (i==Shape) continue;
            const auto& t=copy[i];
            if (host->item_set_label(c,rows[i],zh?t.zh:t.en)!=KEROSENE_OK ||
                (*t.helpEn && host->item_set_description(c,rows[i],zh?t.helpZh:t.helpEn)!=KEROSENE_OK))
                return false;
        }
        // The host copies list options and has no option-text setter.
        if (host->item_set_visible(c,rows[Shape],zh)!=KEROSENE_OK ||
            host->item_set_visible(c,englishShape,!zh)!=KEROSENE_OK) return false;
        chinese=zh;
        return true;
    }
    static void KEROSENE_CALL setLanguage(void* user,int32_t choice) {
        auto& m=*static_cast<Menu*>(user);
        const bool zh=useChinese(choice,m.hostChinese);
        if (m.mode==Mode::Hosted && zh!=m.chinese) m.translate(zh);
    }
    template<bool fromChinese>
    static void KEROSENE_CALL setShape(void* user,int32_t value) {
        auto& m=*static_cast<Menu*>(user);
        if (m.mode!=Mode::Hosted) return;
        m.diamond=value!=0;
        // Only the original row owns the saved key. Setters do not fire callbacks.
        m.host->item_set_list(m.host->context,fromChinese?m.englishShape:m.rows[Shape],m.diamond);
    }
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
        return {std::clamp(int(radius),5,maxRadiusMeters),std::clamp(int(limit),1,int(maxDrawn)),
                std::clamp(int(opacity),10,100),diamond!=0,distance!=0};
    }
    void load(const Defaults& d) {
        hostChinese=d.hostChinese;
        chinese=useChinese(d.language,hostChinese);
        enabled=d.enabled!=0; assist=d.assist!=0; strength=std::clamp(d.strength,0,100);
        radius=std::clamp(d.radius,5,maxRadiusMeters); limit=std::clamp(d.limit,1,int(maxDrawn));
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
        const bool zh=m.chinese;
        const char* label=!m.ready ? (zh?"未就绪":"Not ready") :
                          !m.enabled ? (zh?"已关闭":"Disabled") :
                          m.bypass ? (zh?"临时原版":"Original view") :
                          !m.active ? (zh?"等待专注":"Waiting for Focus") :
                          m.clean ? (zh?"纯净模式":"Clean mode") :
                          !m.assist ? (zh?"标记已关":"Markers off") : nullptr;
        if (label) std::snprintf(out,size,"%s",label);
        else std::snprintf(out,size,zh?"显示 %u 个":"Markers: %u",m.drawn.load());
    }
    static void KEROSENE_CALL event(void* user,const KeroEventV1* e) {
        auto& m=*static_cast<Menu*>(user);
        if (!e || e->size<sizeof(*e)) return;
        if (e->type==KEROSENE_EVENT_EFFECTS_OFF) m.bypass=true;
        if (e->type==KEROSENE_EVENT_CLEAN_MODE_CHANGED && e->data &&
            e->data_size>=sizeof(KeroCleanModeV1))
            m.clean=static_cast<const KeroCleanModeV1*>(e->data)->on!=0;
    }
    // Use host callbacks only on the UI fiber, never from the game or script loop.
    int32_t attach(const KeroseneApiV1* api,const Defaults& d) {
        stop();
        if (!api || !KEROSENE_API_HAS(api,item_set_saved) ||
            api->abi_major!=KEROSENE_ADDON_ABI_MAJOR || api->abi_minor<1 ||
            !api->menu_create || !api->add_header || !api->add_info || !api->add_toggle ||
            !api->add_int || !api->add_list || !api->get_state || !api->item_set_saved ||
            !api->item_set_label || !api->item_set_description || !api->item_set_visible ||
            !api->item_set_list || !api->subscribe) return KEROSENE_UNSUPPORTED_ABI;
        host=api;
        load(d);
        void* c=api->context;
        clean=(api->get_state(c)&KEROSENE_STATE_CLEAN_MODE)!=0;
        const auto page=api->menu_create(c,"FocusLoot · 专注拾取");
        if (!page) return KEROSENE_LIMIT;
        // Kerosene freezes "page/label" as the save key at item_set_saved.
        // Register v3.1.0 keys before applying translated labels.
        auto saved=[&](Row row,KeroItem id) {
            rows[row]=id;
            return id && api->item_set_saved(c,id,1)==KEROSENE_OK;
        };
        auto toggle=[&](Row row,Value& v) {
            return saved(row,api->add_toggle(c,page,copy[row].zh,copy[row].helpZh,v,setValue,&v));
        };
        auto number=[&](Row row,Value& v,int lo,int hi,int step,const char* fmt) {
            return saved(row,api->add_int(c,page,copy[row].zh,copy[row].helpZh,v,lo,hi,step,fmt,setValue,&v));
        };
        static const char* const languages[]={"Auto (Kerosene)","English","简体中文"};
        static const char* const shapesZh[]={"四角框","菱形"};
        static const char* const shapesEn[]={"Corner brackets","Diamond"};
        rows[State]=api->add_info(c,page,copy[State].zh,copy[State].helpZh,status,this);
        if (!rows[State] ||
            !saved(Lang,api->add_list(c,page,copy[Lang].zh,copy[Lang].helpZh,
                                     languages,3,languageChoice(d.language),setLanguage,this)) ||
            !saved(Enable,api->add_toggle(c,page,copy[Enable].zh,copy[Enable].helpZh,
                                         enabled,setEnabled,this)) ||
            !number(Strength,strength,0,100,5,"%d%%") ||
            !(rows[ThroughWalls]=api->add_header(c,page,copy[ThroughWalls].zh)) ||
            !toggle(Markers,assist) || !number(Radius,radius,5,maxRadiusMeters,5,"%d m") ||
            !saved(Shape,api->add_list(c,page,copy[Shape].zh,copy[Shape].helpZh,
                                       shapesZh,2,diamond,setShape<true>,this)) ||
            !(englishShape=api->add_list(c,page,copy[Shape].en,copy[Shape].helpEn,
                                         shapesEn,2,diamond,setShape<false>,this)) ||
            !toggle(Distance,distance) || !number(Opacity,opacity,10,100,5,"%d%%") ||
            !number(Limit,limit,1,maxDrawn,1,"%d") ||
            !(rows[Categories]=api->add_header(c,page,copy[Categories].zh)) ||
            !toggle(Cash,cash) || !toggle(Drugs,drugs) || !toggle(Safes,safes) ||
            !toggle(Important,important) || !translate(chinese) ||
            api->subscribe(c,KEROSENE_EVENT_EFFECTS_OFF,event,this)<=0 ||
            api->subscribe(c,KEROSENE_EVENT_CLEAN_MODE_CHANGED,event,this)<=0)
            return KEROSENE_LIMIT;
        mode=Mode::Hosted;
        return KEROSENE_OK;
    }
};
} // namespace nativefocus
