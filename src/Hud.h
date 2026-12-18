#pragma once
#include <cstdio>
#include "Markers.h"

namespace nativefocus {
constexpr unsigned maxDrawn=16,maxProjections=24;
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
        uint64_t generation=0,retry=0;
        float x=0,y=0;
        int meters=0;
        bool visible=false;
    };
    struct Ranked {
        const Marker* point;
        float distance,score;
    };
    Frame frame{};
    std::array<History,capacity> history{};
    std::array<Ranked,capacity> ranked{};
    float aspect=16.f/9;
    uint64_t nextAspect=0;

    template<class Output>
    void draw(Output& out,const Appearance& cfg,Target target,const History& anchor) const {
        const float x=anchor.x,y=anchor.y;
        const float radius=cfg.diamond ? .0085f : .0105f;
        const float rx=radius/aspect,ry=radius;
        const uint32_t rgba=color(target,cfg.opacity);
        auto line=[&](float x1,float y1,float x2,float y2) {
            out.line(x1,y1,x2,y2,.00195f,rgba);
        };
        for (int sx:{-1,1}) for (int sy:{-1,1}) {
            const float hx=rx*sx,hy=ry*sy;
            if (cfg.diamond) line(x+hx,y,x,y+hy);
            else {
                line(x+hx,y+hy,x+hx*.40f,y+hy);
                line(x+hx,y+hy,x+hx,y+hy*.40f);
            }
        }
        if (cfg.distance) {
            char text[16];
            std::snprintf(text,sizeof(text),"%d m",anchor.meters);
            out.text(text,x,y+ry+.003f,.0155f,rgba);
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
        for (unsigned i=0;i<frame.count;++i) {
            const auto& m=frame.points[i];
            auto& h=history[m.slot];
            if (h.generation!=m.generation) h=History{m.generation};
            const float d2=loot::dist2(player,m.position);
            if (d2<=range2) {
                const float d=std::sqrt(d2);
                // Keep a small lead for a visible marker at the display cap.
                // Under overload only, a failed projection yields to untried
                // candidates for 100 ms so off-screen objects cannot starve them.
                const float score=d-(h.visible?.75f:0.f)+(now<h.retry?256.f:0.f);
                ranked[counts.inRange++]={&m,d,score};
            }
        }
        if (!counts.inRange) return counts;
        if (now>=nextAspect) {
            float ratio=out.aspect();
            if (ratio>=.5f && ratio<=6.f) aspect=ratio;
            nextAspect=now+1000;
        }
        const unsigned budget=std::min(counts.inRange,maxProjections);
        std::partial_sort(ranked.begin(),ranked.begin()+budget,ranked.begin()+counts.inRange,
            [](const Ranked& a,const Ranked& b) {
                if (a.score!=b.score) return a.score<b.score;
                return a.point->generation<b.point->generation;
            });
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
            if (!h.visible || std::abs(h.meters-r.distance)>.65f) h.meters=int(r.distance+.5f);
            h.visible=true;
            h.retry=0;
            draw(out,cfg,m.target,h);
            ++counts.drawn;
        }
        return counts;
    }
};
} // namespace nativefocus
