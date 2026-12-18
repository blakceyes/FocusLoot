#include "Highlight.h"
#include "Build.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace nativefocus;

// Keep checks enabled in release builds too.
#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr); \
    std::exit(1); } } while (false)

static Mask mask(float x, float y=0, float z=0, float w=0, float extra=0) {
    Mask m{};
    m.rgba[0]=x; m.rgba[1]=y; m.rgba[2]=z; m.rgba[3]=w;
    m.extras[1]=extra;
    return m;
}

constexpr uint64_t safe=0x5D0FC75B2979B549ull;

static void profiles() {
    // Use independent sample values. A fade scales all six components.
    const struct { Mask m; Target kind; } samples[]={
        {mask(.75f,.25f,.10f), Target::Drug},
        {mask(.75f,0,0,.25f), Target::MoneyOrCode},
        {mask(.75f,0,0,0,.35f), Target::Collection},
        {mask(.50f,0,0,0,.35f), Target::Collection},
        {mask(.75f,0,.35f,0,.40f), Target::Jewelry},
    };
    const Options off{false,false,false,false};
    for (auto sample:samples) {
        for (float fade:{1.f,.84f,.5f,.09f,.003f,.0005f,0.f}) {
            auto m=sample.m;
            for (float& v:m.rgba) v*=fade;
            for (float& v:m.extras) v*=fade;
            CHECK(category(m,{})==(fade ? sample.kind : Target::None));
            CHECK(category(m,off,safe)==Target::None);
            // A tracker or another colour profile must not match by model.
            m.extras[0]=.001f;
            CHECK(category(m,{},safe)==Target::None);
            m.extras[0]=0;
            m.rgba[1]+=.001f;
            CHECK(category(m,{},safe)==Target::None);
        }
    }
    auto onlyCash=off, onlyImportant=off;
    onlyCash.cash=onlyImportant.important=true;
    CHECK(category(samples[1].m,onlyCash)==Target::MoneyOrCode);
    CHECK(category(samples[1].m,onlyImportant)==Target::None);
    CHECK(category(samples[4].m,onlyImportant)==Target::Jewelry);
    CHECK(category(samples[4].m,onlyCash)==Target::None);
    CHECK(category(samples[0].m,onlyImportant)==Target::None);
    for (float x:{0.f,-.5f,.0001f,1.1f,std::numeric_limits<float>::quiet_NaN(),
                  std::numeric_limits<float>::infinity()})
        CHECK(category(mask(x),{},safe)==Target::None);
    std::puts("PASS native profiles, fades, category switches and unrelated channels");
}

static void models() {
    const Mask plain=mask(.45f);
    CHECK(generic(plain) && category(plain,{})==Target::None);
    CHECK(category(plain,{},0x1234ull)==Target::None);
    CHECK(category(plain,{},uint32_t(safe))==Target::None);
    CHECK(category(plain,{},safe)==Target::Safe);
    CHECK(category(plain,{},0x1BEED6BAC0323AC3ull)==Target::Safe);
    CHECK(category(plain,{},0x2921A1782E05A079ull)==Target::Clue);
    CHECK(category(plain,{},0x02F0A54EDC3001D2ull)==Target::MoneyOrCode);
    CHECK(category(plain,{},0x016D1AEB8A3E48D9ull)==Target::Drug);
    CHECK(category(plain,{},0x700A7B9C80F38305ull)==Target::Drug);
    CHECK(category(plain,{},0x12607DC663ABA62Bull)==Target::None); // used cash
    CHECK(category(plain,{},0x929462B02E2B6545ull)==Target::None); // drawer
    CHECK(category(plain,{},0xE50A996124B8E9F2ull)==Target::None); // prop keys
    for (const auto& item:loot::models) {
        Options cfg;
        switch (loot::style(item.kind).group) {
        case loot::Boxes: cfg.boxes=false; break;
        case loot::Money: cfg.cash=false; break;
        case loot::Drugs: cfg.drugs=false; break;
        case loot::Valuables: cfg.important=false; break;
        }
        CHECK(category(plain,cfg,item.key)==Target::None);
    }
    std::puts("PASS generic masks, safe and loot models, exclusions and disabled groups");
}

static void lifecycle() {
    Ledger ledger;
    auto drug=mask(.75f,.25f,.1f);
    Mask end{};
    end.through=-1;
    auto submit=[&](Source source,const Mask& m,uint32_t serial=42,uintptr_t addr=0x1000) {
        return decide(ledger,source,addr,serial,m,category(m,{}));
    };
    for (auto source:{Source::Other,Source::End,Source::Clear})
        CHECK(!submit(source,drug).changed());
    CHECK(!submit(Source::Focus,drug,42,0).changed());
    CHECK(!submit(Source::End,end).changed());
    for (auto source:{Source::Focus,Source::Registered}) {
        for (auto exit:{Source::Focus,Source::Registered,Source::End}) {
            CHECK(submit(source,drug).target==Target::Drug);
            CHECK(submit(source,drug).target==Target::Drug);
            CHECK(!submit(Source::Other,end).changed());
            CHECK(!submit(exit,end,42,0x1100).changed());
            CHECK(submit(exit,end).restore);
            CHECK(!submit(exit,end).changed());
        }
    }
    CHECK(submit(Source::Focus,drug).changed());
    CHECK(!submit(Source::End,end,43).changed()); // same address, new identity
    CHECK(!submit(Source::End,end,42).changed());
    CHECK(submit(Source::Focus,drug,42).changed());
    CHECK(submit(Source::Focus,drug,43).changed());
    CHECK(submit(Source::End,end,43).restore);
    CHECK(!submit(Source::End,end,42).changed());

    for (auto source:{Source::Focus,Source::Registered,Source::Clear,Source::End}) {
        CHECK(submit(Source::Focus,drug).changed());
        Mask explicitClear{};
        CHECK(!submit(source,explicitClear).changed());
        CHECK(!submit(Source::End,end).changed());
        for (float value:{.01f,.5f,1.f,-1.f}) {
            CHECK(submit(Source::Focus,drug).changed());
            auto existing=drug;
            existing.through=value;
            CHECK(!submit(source,existing).changed());
            CHECK(submit(Source::End,end).restore==(value==-1.f));
        }
    }
    // Eight entries share a row. On overflow, leave the ninth object alone.
    for (int i=1;i<=9;++i)
        CHECK(submit(Source::Focus,drug,42,i*0x200000u).changed()==(i<=8));
    for (int i=1;i<=9;++i)
        CHECK(submit(Source::End,end,42,i*0x200000u).restore==(i<=8));
    CHECK(submit(Source::Focus,drug,42,9*0x200000u).changed());
    CHECK(submit(Source::End,end,42,9*0x200000u).restore);
    std::puts("PASS one-time cleanup, address reuse, explicit intensities and ledger capacity");
}

static void copies() {
    static_assert(usedBytes==offsetof(Mask,queue)+sizeof(Mask::queue));
    for (Decision d:{Decision{Target::Drug,false},Decision{Target::None,true},Decision{}}) {
        Mask input=mask(.75f,.25f,.1f);
        input.through=d.restore ? -1.f : (d.changed() ? 0.f : .8f);
        std::memset(input.unused,0x6c,sizeof(input.unused));
        for (unsigned i=0;i<sizeof(input.queue);++i) input.queue[i]=0x40+i;
        unsigned char before[sizeof(Mask)];
        std::memcpy(before,&input,sizeof(input));
        Mask output;
        std::memset(&output,0xa5,sizeof(output));
        prepare(output,input,d,.625f);
        CHECK(std::memcmp(&input,before,sizeof(input))==0);
        CHECK(output.through==(d.restore ? 0.f : d.changed() ? .625f : .8f));
        CHECK(std::memcmp(&output,&input,offsetof(Mask,through))==0);
        CHECK(std::memcmp(output.queue,input.queue,sizeof(input.queue))==0);
        auto bytes=reinterpret_cast<const unsigned char*>(&output);
        for (size_t i=usedBytes;i<sizeof(output);++i) CHECK(bytes[i]==0xa5);
    }
    std::puts("PASS original arguments unchanged, queue bytes and copy boundary preserved");
}

static void sources() {
    const struct { uintptr_t address; Source source; } cases[]={
        {0x2801125,Source::Focus}, {0x280211b,Source::Focus}, {0x280218e,Source::Focus},
        {0x2813415,Source::Registered}, {0x27fc13f,Source::Registered},
        {0x2800be5,Source::End}, {0x2800c48,Source::End}, {0x2800d1a,Source::End},
        {0x147971d,Source::Clear}, {0x280715c,Source::Clear},
    };
    for (auto c:cases) {
        CHECK(sourceOf(c.address)==c.source);
        CHECK(sourceOf(c.address-1)==Source::Other);
        CHECK(sourceOf(c.address+1)==Source::Other);
    }
    CHECK(checks[0].rva==submitRva && checks[0].length>=sizeof(expected));
    for (auto c:checks) CHECK(c.rva && c.length && c.hash);
    const unsigned char sample[]="foobar";
    CHECK(fingerprint(sample,6)==0xbf9cf968u); // FNV-1a reference vector
    std::puts("PASS source whitelist, build metadata and fingerprint reference vector");
}

int main() {
    profiles();
    models();
    lifecycle();
    copies();
    sources();
}
