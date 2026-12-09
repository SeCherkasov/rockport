#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/packages/fepackage.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/customtuningscreen.h"
#include "game/frontend/screens/uiwidgetmenu.h"

#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/widgets/tuning_slider.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::str {
int FormatIgnoringSize(char* destination, int size, const char* format, ...);
unsigned HashFormatted(const char* format, ...);
}
namespace nfs::sweep47 {
int Classify_672f50(void* vehicle);
}
namespace nfs::frontend {
void ElementOrigin_514fd0(void* element, float* across, float* down);
void ElementExtent_515520(void* element, float* across, float* down);

namespace {
using Word __attribute__((may_alias)) = unsigned;

volatile Word& RawWord(void* base, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(
        reinterpret_cast<unsigned>(base) + offset);
}

template <class T>
volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(base) + offset);
}

void* StepLink(void* link) {
    return link == nullptr ? nullptr : reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(link) - 4u);
}

struct SetupHandle {
    CustomTuningScreen* screen;
    void* players;
    void* record;
    alignas(4) unsigned char vehicle[0x14];
    volatile bool armed = false;
};

void ReleaseFailedSetup(void* payload) {
    auto& setup = *static_cast<SetupHandle*>(payload);
    if (setup.armed) {
        setup.armed = false;
        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(setup.vehicle));
    }
}

void CompleteSetup(void* payload) {
    auto& setup = *static_cast<SetupHandle*>(payload);
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(setup.vehicle), RawWord(setup.record, 8));
    setup.armed = true;
    using Upgrade = void(void*, unsigned, unsigned);
    CodeAt<Upgrade>(0x00678ad0u)(setup.vehicle, 5, 1);
    const int induction = ::nfs::sweep47::Classify_672f50(setup.vehicle);
    setup.screen->AddTuningSlider(
        setup.players, setup.record, 6, induction == 1 ? 1u : 0u);
    setup.screen->UpdateSliders();
    reinterpret_cast<UIWidgetMenu*>(setup.screen)->SetInitialOption(1);
    setup.armed = false;
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(setup.vehicle));
}

struct SliderAllocation {
    CustomTuningScreen* screen;
    unsigned index;
    unsigned patched;
    unsigned flag;
    void* block = nullptr;
    TuningSlider* record = nullptr;
    unsigned firstLookupKey = 0;
    volatile bool armed = false;
};

void ReleaseFailedSlider(void* payload) {
    auto& allocation = *static_cast<SliderAllocation*>(payload);
    if (allocation.armed) {
        allocation.armed = false;
        ::nfs::memory::runtime::Release(allocation.block);
    }
}

void ConstructSlider(void* payload) {
    auto& allocation = *static_cast<SliderAllocation*>(payload);
    void* const block = ::nfs::memory::runtime::Allocate(0xf8);
    allocation.block = block;
    allocation.armed = true;
    auto* const slider = static_cast<TuningSlider*>(block);
    if (slider != nullptr) {
        const unsigned rowKey = CustomTuningScreen::SliderRowKey(
            allocation.index, static_cast<unsigned char>(allocation.patched),
            static_cast<unsigned char>(allocation.flag));
        const unsigned labelKey = CustomTuningScreen::SliderKey(
            allocation.index, static_cast<unsigned char>(allocation.flag));
        slider->Initialize(allocation.index, labelKey, rowKey,
                           static_cast<unsigned char>(allocation.patched));
    }
    allocation.record = slider;
    allocation.firstLookupKey =
        static_cast<volatile CustomTuningScreen*>(allocation.screen)->labelKey;
    allocation.armed = false;
}
}  // namespace

void CustomTuningScreen::Setup() {
    auto* const fields = static_cast<volatile CustomTuningScreen*>(this);
    void* const database = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    unsigned key;
    if ((Field<unsigned char>(database, 0x12c) & 1u) != 0) {
        key = RawWord(Field<void*>(database, 0x10), 0xa8);
    } else {
        const unsigned row = RawWord(database, 0x18);
        key = RawWord(database, row * 0x18u + 0x2cu);
    }
    void* const players = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(Field<void*>(database, 0x10)) + 0x414u);
    void* record = nullptr;
    for (unsigned index = 0; index < 0xc8; ++index) {
        if (RawWord(players, index * 0x14u) == key) {
            record = reinterpret_cast<void*>(
                reinterpret_cast<unsigned>(players) + index * 0x14u);
            break;
        }
    }
    record = ::nfs::Opaque(record);
    const unsigned slot = Field<unsigned char>(record, 0x10);
    void* customization = nullptr;
    if (slot <= 0x4b) {
        customization = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(players) + slot * 0x198u + 0xfa0u);
    }
    fields->settings = customization;
    if (customization != nullptr) {
        // Forward DWORD copies preserve the native REP MOVSD overlap behavior.
        for (unsigned index = 0; index < 0x66; ++index) {
            const unsigned word = RawWord(customization, index * 4u);
            RawWord(this, 0x130u + index * 4u) = word;
        }
        fields->presetWord = RawWord(customization, 0x18c);
    }
    for (unsigned index = 0; index < 6; ++index) {
        AddTuningSlider(players, record, index, 0);
    }
    SetupHandle setup{this, players, record};
    platform::RunWithRuntimeCleanup(CompleteSetup, ReleaseFailedSetup, &setup);
}

void CustomTuningScreen::AddTuningSlider(
    void* players, void* source, unsigned index, unsigned flag) {
    auto* const fields = static_cast<volatile CustomTuningScreen*>(this);
    const unsigned char available = IsTuningAvailable(players, source, index);
    const unsigned patched = (index & 0xffffff00u) | available;
    SliderAllocation allocation{this, index, patched, flag};
    platform::RunWithRuntimeCleanup(
        ConstructSlider, ReleaseFailedSlider, &allocation);
    auto* const slider = allocation.record;
    using Lookup = unsigned NFS_THISCALL(void*, unsigned);
    using LookupHandle = void* NFS_THISCALL(void*, unsigned);
    RawWord(slider, 0x2c) = CodeAt<Lookup>(0x00573cc0u)(
        this, allocation.firstLookupKey);
    RawWord(slider, 0x30) = CodeAt<Lookup>(0x00573cc0u)(this, fields->valueKey);
    RawWord(slider, 0x24) = CodeAt<Lookup>(0x00573d80u)(this, fields->unkBcKey);

    char text[0x40];
    unsigned count = fields->rowCount;
    const char* format = fields->rowFormat;
    ::nfs::str::FormatIgnoringSize(
        text, 0x40, reinterpret_cast<const char*>(NFS_AT(numberedNameFormat)),
        format, count);
    slider->InitializeArrows(fields->package, text);

    count = fields->rowCount;
    format = fields->rowFormat;
    ::nfs::str::FormatIgnoringSize(
        text, 0x40, reinterpret_cast<const char*>(NFS_AT(rdata_008A1964)),
        format, count);
    // Capture the package before HashFormatted can call out.
    void* const packageName = fields->package;
    const unsigned groupKey = ::nfs::str::HashFormatted(text);
    Field<void*>(slider, 0x5c) = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(packageName), groupKey);
    Field<void*>(slider, 0x4c) =
        CodeAt<LookupHandle>(0x00573d10u)(this, fields->leftKey);
    Field<void*>(slider, 0x50) =
        CodeAt<LookupHandle>(0x00573d10u)(this, fields->rightKey);

    void* const tail = fields->itemTail;
    void* const sentinel = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0x2cu);
    void* const link = reinterpret_cast<void*>(reinterpret_cast<unsigned>(slider) + 4u);
    Field<void*>(tail, 0) = link;
    fields->itemTail = link;
    Field<void*>(link, 0) = sentinel;
    Field<void*>(link, 4) = tail;

    long double advanced;
    asm volatile("flds %1\n\tfadds %2"
                 : "=t"(advanced)
                 : "m"(fields->rowHeight), "m"(fields->rowSpacing)
                 : "memory");
    fields->rowCount = fields->rowCount + 1u;
    asm volatile("fadds %2\n\tfsts %0\n\tfstps %1"
                 : "=m"(fields->rowOffset), "=m"(fields->nextOffset)
                 : "m"(fields->rowOffset), "t"(advanced)
                 : "st", "memory");

    alignas(4) unsigned char scratch[16];
    ::nfs::StoreWord(scratch, 0, players);
    ::nfs::StoreWord(scratch, 4, allocation.block);
    ::nfs::StoreWord(scratch, 8, patched);
    ::nfs::StoreWord(scratch, 12, flag);
    ElementOrigin_514fd0(Field<void*>(slider, 0x50),
                        reinterpret_cast<float*>(scratch + 8),
                        reinterpret_cast<float*>(scratch));
    ElementExtent_515520(Field<void*>(slider, 0x50),
                        reinterpret_cast<float*>(scratch + 4),
                        reinterpret_cast<float*>(scratch + 12));
    const long double reach = Field<float>(scratch, 4);
    const long double origin = Field<float>(scratch, 8);
    Field<float>(slider, 0x14) =
        static_cast<float>(__builtin_fabsl((reach + origin) - origin));
}

void CustomTuningScreen::UpdateSliders() {
    auto* const fields = static_cast<volatile CustomTuningScreen*>(this);
    ApplyPresetScript(fields->presetWord);
    const unsigned preset = fields->presetWord;
    void* node = StepLink(fields->itemHead);
    void* const row = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(this) + (preset + 0x16u) * 0x1cu);
    void* const sentinel = StepLink(reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(this) + 0x2cu));
    while (node != sentinel) {
        using Limit = long double(unsigned);
        long double result = CodeAt<Limit>(0x0066ca10u)(RawWord(node, 0xf4));
        float low;
        asm volatile("fstps %0" : "=m"(low) : "t"(result) : "st", "memory");
        result = CodeAt<Limit>(0x0066ca20u)(RawWord(node, 0xf4));
        float high;
        asm volatile("fstps %0" : "=m"(high) : "t"(result) : "st", "memory");
        long double difference;
        asm volatile("flds %1" : "=t"(difference) : "m"(high) : "memory");
        const unsigned index = RawWord(node, 0xf4);
        asm volatile("fsubs %1" : "+t"(difference) : "m"(low) : "memory");
        const unsigned current = RawWord(row, index * 4u);
        auto& scale = *reinterpret_cast<const volatile float*>(NFS_AT(rdata_0089F24C));
        float step;
        asm volatile("fmuls %1\n\tfstps %0"
                     : "=m"(step) : "m"(scale), "t"(difference)
                     : "st", "memory");
        static_cast<TuningSlider*>(node)->SetRange(
            __builtin_bit_cast(unsigned, low), __builtin_bit_cast(unsigned, high),
            __builtin_bit_cast(unsigned, step), current);
        using Refresh = void NFS_THISCALL(void*);
        void* const table = Field<void*>(node, 0);
        auto* const refresh = Field<Refresh*>(table, 0xc);
        refresh(node);
        node = StepLink(Field<void*>(node, 4));
    }
}

void CustomTuningScreen::StepPreset(int direction) {
    auto* const fields = static_cast<volatile CustomTuningScreen*>(this);
    if (fields->helpShown != 0) {
        return;
    }
    const unsigned current = fields->presetWord;
    unsigned next = current;
    if (direction == 1) {
        next = current + 1u;
        if (__builtin_bit_cast(int, next) > 2) {
            next = 0;
        }
    } else if (direction == -1) {
        next = current - 1u;
        if (__builtin_bit_cast(int, next) < 0) {
            next = 2;
        }
    }
    if (next != current) {
        fields->presetWord = next;
        UpdateSliders();
    }
}
}  // namespace nfs::frontend
