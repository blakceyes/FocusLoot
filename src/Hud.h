#pragma once
#include <cstdio>
#include "Markers.h"

namespace nativefocus {
constexpr unsigned maxDrawn=16,maxProjections=24;
constexpr int maxRadiusMeters=1000;
struct Appearance {
    int radius=60,limit=12,opacity=90;
    bool diamond=false,distance=false;
};
inline uint32_t color(Target target,int opacity) noexcept {
    uint32_t value=loot::sky;
    switch (target) {
        case Target::MoneyOrCode:value=loot::mint;break;
        case Target::Drug:value=loot::violet;break;
        case Target::Safe:value=loot::gold;break;
        default:break;
    }
    return (value&0xffffff00u)|uint32_t((opacity*255+50)/100);
}
struct DrawCounts { unsigned inRange=0,projected=0,drawn=0; };
struct Hud {
    struct History {
        uint64_t generation=0,retry=0,lastSelected=0;
        float x=0,y=0;
        int meters=0;
        bool visible=false;
        char label[16]{};
    };
    struct Ranked {
        const Marker* point;
        float distance,score;
    };
    Frame frame{};
    std::array<History,frameCapacity> history{};
    std::array<Ranked,frameCapacity> ranked{};
    float aspect=16.f/9;
    uint64_t nextAspect=0,round=0;

    template<class Output>
    void draw(Output& out,const Appearance& cfg,Target target,History& anchor) const {
        const float x=anchor.x,y=anchor.y;
        const float radius=cfg.diamond ? .0085f : .0105f;
        const float rx=radius/aspect,ry=radius;
        const uint32_t rgba=color(target,cfg.opacity);
        auto line=[&](float x1,float y1,float x2,float y2) {
            out.line(x1,y1,x2,y2,.00195f,rgba);
        };
        out.layers.marker(x,y,aspect,cfg.diamond,rgba,[&](float cx,float cy) {
            for (int sx:{-1,1}) for (int sy:{-1,1}) {
                const float hx=rx*sx,hy=ry*sy;
                if (cfg.diamond) line(cx+hx,cy,cx,cy+hy);
                else {
                    line(cx+hx,cy+hy,cx+hx*.40f,cy+hy);
                    line(cx+hx,cy+hy,cx+hx,cy+hy*.40f);
                }
            }
        });
        if (cfg.distance) {
            if (!anchor.label[0])
                std::snprintf(anchor.label,sizeof(anchor.label),"%d m",anchor.meters);
            out.text(anchor.label,x,y+ry+.003f,.0155f,rgba);
        }
    }

    // Only the script fiber calls Output. No lock is held here. Project the
    // same world point each frame, never a screen-space layout or a cached
    // point when the current projection fails.
    template<class Output>
    DrawCounts render(Output& out,const Appearance& cfg,Vector3 player,uint64_t now) {
        DrawCounts counts{};
        if (!frame.count || !validWorld(player)) return counts;
        const float range2=float(cfg.radius)*cfg.radius;
        const float retryPenalty=float(cfg.radius)+1.f;
        for (unsigned i=0;i<frame.count;++i) {
            const auto& m=frame.points[i];
            auto& h=history[m.slot];
            if (h.generation!=m.generation) h=History{m.generation};
            const float d2=loot::dist2(player,m.position);
            if (d2<=range2) {
                const float d=std::sqrt(d2);
                // Keep a small lead for a visible marker at the display cap.
                // A recent miss gives other selected points priority for 100 ms.
                const float score=d-(h.visible?.75f:0.f)+(now<h.retry?retryPenalty:0.f);
                ranked[counts.inRange++]={&m,d,score};
            } else h.visible=false;
        }
        if (!counts.inRange) return counts;
        out.layers.newFrame();
        if (now>=nextAspect) {
            float ratio=out.aspect();
            if (ratio>=.5f && ratio<=6.f) aspect=ratio;
            nextAspect=now+1000;
        }
        const unsigned budget=std::min(counts.inRange,maxProjections);
        const auto nearer=[](const Ranked& a,const Ranked& b) {
            if (a.score!=b.score) return a.score<b.score;
            return a.point->generation<b.point->generation;
        };
        const auto begin=ranked.begin();
        const auto end=begin+budget;
        if (counts.inRange>budget) {
            // Keep four immediate near probes for quick camera turns. Even
            // with all 16 markers visible, four other probes still rotate.
            constexpr unsigned nearProbes=4;
            static_assert(nearProbes+maxDrawn<maxProjections);
            const auto all=begin+counts.inRange;
            // Reserve last frame's visible markers before selecting new ones.
            const auto pending=std::partition(begin,all,[&](const Ranked& r) {
                return history[r.point->slot].visible;
            });
            const auto rotate=std::min(pending, end-nearProbes)+nearProbes;
            if (pending<rotate) std::partial_sort(pending,rotate,all,nearer);
            std::nth_element(rotate,end,all,[&](const Ranked& a,const Ranked& b) {
                const auto& x=history[a.point->slot];
                const auto& y=history[b.point->slot];
                if (x.lastSelected!=y.lastSelected) return x.lastSelected<y.lastSelected;
                return nearer(a,b);
            });
            ++round;
            for (auto it=begin;it!=end;++it) history[it->point->slot].lastSelected=round;
        }
        std::sort(begin,end,nearer);
        const unsigned limit=unsigned(std::clamp(cfg.limit,1,int(maxDrawn)));
        for (unsigned i=0;i<counts.inRange;++i) {
            const auto& r=ranked[i];
            const Marker& m=*r.point;
            auto& h=history[m.slot];
            if (i>=budget || counts.drawn>=limit) { h.visible=false; continue; }
            float x=-1,y=-1;
            ++counts.projected;
            if (!out.project(m.position,x,y) || !(x>=0 && x<=1 && y>=0 && y<=1)) {
                h.visible=false;
                h.retry=now+100;
                continue;
            }
            // Suppress only sub-pixel motion. Larger camera movement tracks
            // immediately. A distance label changes only after a 15 cm margin.
            const float dx=(x-h.x)*aspect,dy=y-h.y;
            if (!h.visible || dx*dx+dy*dy>.00045f*.00045f) {
                h.x=x;
                h.y=y;
            }
            if (!h.visible || std::abs(h.meters-r.distance)>.65f) {
                const int meters=int(r.distance+.5f);
                if (meters!=h.meters) h.label[0]=0;
                h.meters=meters;
            }
            h.visible=true;
            h.retry=0;
            draw(out,cfg,m.target,h);
            ++counts.drawn;
        }
        return counts;
    }
};
} // namespace nativefocus
