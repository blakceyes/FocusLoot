#pragma once
#include <cstdint>

namespace nativefocus {
// Optional ViceHook 0.21 exports. The script fiber owns the four marker
// colours and releases their recordings from the plugin unload handler.
struct Layers {
    int (*begin)(int)=nullptr;
    void (*end)()=nullptr;
    void (*draw)(int,float,float)=nullptr;
    void (*freeLayer)(int)=nullptr;

    void newFrame() {
        failed=false;
        for (auto& e:entries) e.queued=false;
    }
    template<class Paint>
    void marker(float x,float y,float aspect,bool diamond,uint32_t rgba,Paint paint) {
        if (!begin || !end || !draw || !freeLayer) return paint(x,y);
        Entry* slot=nullptr;
        for (auto& e:entries) {
            if (!e.id) { slot=&e; break; }
            if ((e.rgba>>8)!=(rgba>>8)) continue;
            if (e.rgba==rgba && e.aspect==aspect && e.diamond==diamond) {
                e.queued=true;
                return draw(e.id,x,y);
            }
            // ViceHook expands layer ids at frame end. Never overwrite a
            // recording already referenced by this frame.
            if (e.queued) return paint(x,y);
            slot=&e;
            break;
        }
        if (!slot || failed) return paint(x,y);
        const int id=begin(slot->id);
        if (id<=0) {
            failed=true;
            return paint(x,y);
        }
        // layerDraw translates each line endpoint by the supplied offset.
        paint(0.f,0.f);
        end();
        *slot={id,rgba,aspect,diamond,true};
        draw(id,x,y);
    }
    void release() {
        for (auto& e:entries) {
            if (e.id && freeLayer) freeLayer(e.id);
            e={};
        }
        failed=false;
    }

private:
    struct Entry {
        int id=0;
        uint32_t rgba=0;
        float aspect=0;
        bool diamond=false,queued=false;
    };
    Entry entries[4]{};
    bool failed=false;
};
} // namespace nativefocus
