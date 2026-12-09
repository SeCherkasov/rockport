#include "game/containers/intrusive_list_disposal.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void ElementExtent_515520(void*, float*, float*);
void ElementOrigin_514fd0(void*, float*, float*);
void* SelectNodeOfKind1_5251a0(const char*, const void*);
}
namespace nfs::str { unsigned HashUpperUnsigned(const char*); }
namespace nfs::frontend {
struct SliderRowList::Lifetime {
    SliderRowList* owner;
    const char* screen;
    const char* label;
    const char* sliderName;
    unsigned char axis, stretchHandle, wrap, style;
    volatile int stage;
};

void SliderRowList::ReleaseStage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 1) reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&state.owner->data)->Clear();
    else reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&state.owner->rows)->Clear();
}
void SliderRowList::Unwind(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseStage, Unwind, payload);
}
void SliderRowList::Construct(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* owner = state.owner;
    auto* fields = static_cast<volatile SliderRowList*>(owner);
    fields->table = NFS_AT(rdata_0089D344, 8);
    fields->packageName = state.screen;
    fields->rows.next = &owner->rows;
    fields->rows.previous = &owner->rows;
    state.stage = 0;
    fields->data.next = &owner->data;
    fields->data.previous = &owner->data;
    state.stage = 1;
    fields->displayRowCount = 0;
    fields->datumCount = 0;
    fields->viewPosition = 0;
    fields->selectedDatum = nullptr;
    fields->firstVisible = nullptr;
    fields->selectedRow = nullptr;
    fields->region = nullptr;
    owner->scrollbar.Initialize(const_cast<char*>(state.screen), state.sliderName,
        state.axis, state.stretchHandle, 0);
    // These are word clears in the native constructor; retain their bit pattern.
    static_cast<volatile SliderRowList*>(owner)->originXBits = 0;
    static_cast<volatile SliderRowList*>(owner)->originYBits = 0;
    static_cast<volatile SliderRowList*>(owner)->extentXBits = 0;
    static_cast<volatile SliderRowList*>(owner)->extentYBits = 0;
    fields->axis = state.axis;
    fields->hasRegion = 1;
    fields->selectionDirty = 0;
    fields->wrap = state.wrap;
    fields->style = state.style;
    fields->inputMessage = 0x406415e3u;
    fields->unk_ac = 0;
    fields->pending = nullptr;
    owner->BindRegion(state.label, state.screen);
    state.stage = -1;
}
void SliderRowList::BindRegion(const char* label, const char* screen) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    if (label == nullptr) { fields->hasRegion = 0; return; }
    unsigned key = str::HashUpperUnsigned(label);
    void* node = SelectNodeOfKind1_5251a0(screen, reinterpret_cast<const void*>(key));
    fields->region = node;
    ElementOrigin_514fd0(node, &originX, &originY);
    ElementExtent_515520(fields->region, &extentX, &extentY);
}
void SliderRowList::Initialize(const char* screen, const char* label,
        const char* sliderName, unsigned char axis, unsigned char stretchHandle,
        unsigned char wrap, unsigned char style) {
    Lifetime state{this, screen, label, sliderName, axis, stretchHandle, wrap, style, -1};
    platform::RunWithRuntimeCleanup(Construct, Unwind, &state);
}
void SliderRowList::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    static_cast<volatile SliderRowList*>(state.owner)->table = NFS_AT(rdata_0089D344, 8);
    state.stage = 0;
    reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&state.owner->data)->Clear();
    state.stage = -1;
    reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&state.owner->rows)->Clear();
}
void SliderRowList::Destroy() {
    Lifetime state{this, nullptr, nullptr, nullptr, 0, 0, 0, 0, -1};
    platform::RunWithRuntimeCleanup(DestroyBody, Unwind, &state);
}

void* NFS_THISCALL ConstructSliderRow_592170(void* self, const char* screen,
        const char* label, const char* sliderName, unsigned char axis,
        unsigned char stretchHandle, unsigned char wrap, unsigned char style) {
    static_cast<SliderRowList*>(self)->Initialize(screen, label, sliderName,
        axis, stretchHandle, wrap, style);
    return self;
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00592170, nfs::frontend::ConstructSliderRow_592170);
NFS_DIAGNOSTIC_CODE(0x00592170, nfs::frontend::ConstructSliderRow_592170);
