#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/slider_control.h"

#include "core/opaque.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}

namespace nfs::frontend {
void ClearSubtree(void* node);
void MarkSubtree(void* node);
void SelectEntryByKey(void* node, const void* key, char clear);

namespace {
using Word __attribute__((may_alias)) = unsigned;

long double Load(const volatile float& value) {
    long double result;
    asm volatile("flds %1" : "=t"(result) : "m"(value) : "memory");
    return result;
}

long double Wide(unsigned word) {
    const float value = __builtin_bit_cast(float, word);
    return Load(value);
}

void StoreAndKeep(volatile float& destination, long double value) {
    asm volatile("fsts %0" : "=m"(destination) : "t"(value) : "memory");
}

// Native Step publishes its bound into the borrowed incoming word.
void StoreWordAndKeep(volatile unsigned& destination, long double value) {
    asm volatile("fsts %0" : "=m"(destination) : "t"(value) : "memory");
}

void Store(volatile float& destination, long double value) {
    asm volatile("fstps %0" : "=m"(destination) : "t"(value) : "st", "memory");
}

void SelectOnFour(volatile SliderControl* fields, unsigned key) {
    const void* const name = reinterpret_cast<const void*>(key);
    SelectEntryByKey(fields->frame, name, 1);
    SelectEntryByKey(fields->bar, name, 1);
    SelectEntryByKey(fields->label, name, 1);
    SelectEntryByKey(fields->unkC, name, 1);
}
}  // namespace

void SliderControl::Initialize() {
    Destroy();
    ClearState();
}

void SliderControl::ClearState() {
    auto* const words = reinterpret_cast<volatile Word*>(this);
    for (unsigned index = 1; index != 15; ++index) {
        words[index] = 0;
    }
}

void SliderControl::Destroy() {
    static_cast<volatile SliderControl*>(this)->table = NFS_AT(rdata_0089B070);
}

SliderControl* SliderControl::Delete(unsigned flags) {
    const bool release = (flags & 1u) != 0;
    ::nfs::Keep(release);
    Destroy();
    if (release) {
        ::nfs::memory::runtime::Release(this);
    }
    return this;
}

long double SliderControl::Value() const {
    return Load(static_cast<const volatile SliderControl*>(this)->value);
}

bool SliderControl::Step(unsigned message) {
    return StepBorrowed(&message);
}

bool SliderControl::StepBorrowed(volatile unsigned* messageCell) {
    const unsigned message = *messageCell;
    auto* const fields = static_cast<volatile SliderControl*>(this);
    bool changed = false;
    if (message == 0xb5971bf1u) {
        const long double increment = Load(fields->increment);
        const unsigned previous = fields->valueWord;
        long double selected = increment + fields->value;
        fields->previousWord = previous;
        const long double bound = Load(fields->upper);
        StoreWordAndKeep(*messageCell, bound);
        if (bound < selected) {
            selected = Wide(*messageCell);
        }
        StoreAndKeep(fields->value, selected);
        if (selected != Load(fields->upper)) {
            changed = true;
        } else {
            const long double freshBound = Load(fields->upper);
            changed = Load(fields->previous) != freshBound;
        }
    } else if (message == 0x9120409eu) {
        const long double current = Load(fields->value);
        const unsigned previous = fields->valueWord;
        long double selected = current - fields->increment;
        fields->previousWord = previous;
        const long double bound = Load(fields->lower);
        StoreWordAndKeep(*messageCell, bound);
        if (bound > selected) {
            selected = Wide(*messageCell);
        }
        StoreAndKeep(fields->value, selected);
        if (selected != Load(fields->lower)) {
            changed = true;
        } else {
            const long double freshBound = Load(fields->lower);
            changed = Load(fields->previous) != freshBound;
        }
    }
    fields->Dispatch().updateGeometry(this);
    return changed;
}

void SliderControl::BindAndConfigure(
    unsigned pageWord, unsigned nameWord, unsigned lowerWord, unsigned upperWord,
    unsigned incrementWord, unsigned startWord, unsigned scaleWord) {
    BindAndConfigureBorrowed(
        pageWord, nameWord, &lowerWord, &upperWord, &incrementWord, &startWord,
        &scaleWord);
}

void SliderControl::BindAndConfigureBorrowed(
    unsigned pageWord, unsigned nameWord, const volatile unsigned* lowerWord,
    const volatile unsigned* upperWord, const volatile unsigned* incrementWord,
    const volatile unsigned* startWord, const volatile unsigned* scaleWord) {
    auto* const fields = static_cast<volatile SliderControl*>(this);
    fields->Dispatch().bind(
        this, reinterpret_cast<void*>(pageWord),
        reinterpret_cast<const char*>(nameWord));
    // 56CAF4..56CB0D reads these original cells after the bind callback.
    const unsigned scale = *scaleWord;
    const unsigned start = *startWord;
    const unsigned table = fields->table;
    const unsigned increment = *incrementWord;
    const unsigned upper = *upperWord;
    const unsigned lower = *lowerWord;
    reinterpret_cast<const volatile Table*>(table)->configure(
        this, lower, upper, increment, start, scale);
}

void SliderControl::Configure(
    unsigned lowWord, unsigned highWord, unsigned incrementWord,
    unsigned startWord, unsigned widthWord) {
    ConfigureBorrowed(&lowWord, &highWord, &incrementWord, &startWord, &widthWord);
}

void SliderControl::ConfigureBorrowed(
    const volatile unsigned* lowWord, const volatile unsigned* highWord,
    const volatile unsigned* incrementWord, const volatile unsigned* startWord,
    const volatile unsigned* widthWord) {
    auto* const fields = static_cast<volatile SliderControl*>(this);
    const long double incoming = Wide(*startWord);
    const unsigned high = *highWord;
    const bool aboveLower = incoming > Wide(*lowWord);
    const unsigned low = *lowWord;
    ::nfs::Keep(aboveLower);
    fields->upperWord = high;
    fields->lowerWord = low;
    long double selected = aboveLower ? Wide(*startWord) : Wide(*lowWord);
    if (!(selected < Wide(*highWord))) {
        selected = Wide(*highWord);
    }
    const unsigned increment = *incrementWord;
    StoreAndKeep(fields->value, selected);
    const unsigned width = *widthWord;
    Store(fields->initial, selected);
    fields->stepWord = increment;
    fields->scaleWord = width;
}

void SliderControl::SetValue(unsigned word) {
    SetValueBorrowed(&word);
}

void SliderControl::SetValueBorrowed(volatile unsigned* word) {
    auto* const fields = static_cast<volatile SliderControl*>(this);
    const long double lower = Load(fields->lower);
    const unsigned previous = fields->valueWord;
    const long double incoming = Wide(*word);
    fields->previousWord = previous;
    long double selected = lower;
    if (incoming > lower) {
        selected = Wide(*word);
    }
    const unsigned highWord = fields->upperWord;
    // 56CD3F overwrites original S4 before the upper comparison.
    *word = highWord;
    if (selected < Wide(*word)) {
        Store(fields->value, selected);
    } else {
        fields->valueWord = *word;
    }
}

void SliderControl::Bind(void* page, const char* name) {
    if (page == nullptr || name == nullptr) {
        return;
    }
    auto* const fields = static_cast<volatile SliderControl*>(this);
    unsigned key = ::nfs::str::HashFormatted(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A102C)), name);
    fields->frame = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(page), key, FEObjectKind::Image);
    key = ::nfs::str::HashFormatted(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1020)), name);
    fields->bar = FEPackage::FindCurrentObjectByHash(static_cast<const char*>(page), key, FEObjectKind::Image);
    key = ::nfs::str::HashFormatted(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1014)), name);
    fields->unkC = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(page), key, FEObjectKind::Image);
    key = ::nfs::str::HashFormatted(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1008)), name);
    fields->firstMarker = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(page), key, FEObjectKind::Image);
    key = ::nfs::str::HashFormatted(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A0FF8)), name);
    fields->secondMarker = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(page), key, FEObjectKind::Image);
    key = ::nfs::str::HashFormatted(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A0FEC)), name);
    fields->label = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(page), key, FEObjectKind::Text);
}

void SliderControl::SetHidden(char hidden) {
    auto* const fields = static_cast<volatile SliderControl*>(this);
    if (hidden != 0) {
        ClearSubtree(fields->frame);
        ClearSubtree(fields->bar);
        ClearSubtree(fields->label);
        ClearSubtree(fields->unkC);
    } else {
        MarkSubtree(fields->label);
        MarkSubtree(fields->frame);
        MarkSubtree(fields->bar);
        MarkSubtree(fields->unkC);
    }
}

void SliderControl::Highlight() {
    SelectOnFour(this, 0x249db7b7u);
}

void SliderControl::Unhighlight() {
    SelectOnFour(this, 0x7ab5521au);
}

void SliderControl::SetOrigin(unsigned xWord, unsigned yWord) {
    auto* const fields = static_cast<volatile SliderControl*>(this);
    using Place = void(void*, unsigned, unsigned);
    CodeAt<Place>(0x00524cc0u)(fields->frame, xWord, yWord);
    CodeAt<Place>(0x00524cc0u)(fields->bar, xWord, yWord);
}

void NFS_THISCALL SliderControl::DestroyStorage(SliderControl* control) {
    control->Destroy();
}

long double NFS_THISCALL SliderControl::ValueStorage(const SliderControl* control) {
    return control->Value();
}

SliderControl* NFS_THISCALL SliderControl::DeleteStorage(
    SliderControl* control, unsigned flags) {
    const volatile unsigned char capturedFlags = static_cast<unsigned char>(flags);
    return control->Delete(capturedFlags);
}

SliderControl* NFS_THISCALL SliderControl::InitializeStorage(SliderControl* control) {
    control->Initialize();
    return control;
}

bool NFS_THISCALL SliderControl::StepStorage(
    SliderControl* control, unsigned message) {
    return control->StepBorrowed(&message);
}

void NFS_THISCALL SliderControl::BindAndConfigureStorage(
    SliderControl* control, unsigned pageWord, unsigned nameWord,
    unsigned lowerWord, unsigned upperWord, unsigned incrementWord,
    unsigned startWord, unsigned scaleWord) {
    control->BindAndConfigureBorrowed(
        pageWord, nameWord, &lowerWord, &upperWord, &incrementWord, &startWord,
        &scaleWord);
}

void NFS_THISCALL SliderControl::ConfigureStorage(
    SliderControl* control, unsigned lowerWord, unsigned upperWord,
    unsigned incrementWord, unsigned startWord, unsigned scaleWord) {
    control->ConfigureBorrowed(
        &lowerWord, &upperWord, &incrementWord, &startWord, &scaleWord);
}

void NFS_THISCALL SliderControl::UpdateGeometryStorage(SliderControl* control) {
    control->UpdateGeometry();
}

void NFS_THISCALL SliderControl::SetHiddenStorage(
    SliderControl* control, char hidden) {
    control->SetHidden(hidden);
}

void NFS_THISCALL SliderControl::SetValueStorage(
    SliderControl* control, unsigned valueWord) {
    control->SetValueBorrowed(&valueWord);
}

void NFS_THISCALL SliderControl::HighlightStorage(SliderControl* control) {
    control->Highlight();
}

void NFS_THISCALL SliderControl::UnhighlightStorage(SliderControl* control) {
    control->Unhighlight();
}

void NFS_THISCALL SliderControl::SetOriginStorage(
    SliderControl* control, unsigned xWord, unsigned yWord) {
    control->SetOrigin(xWord, yWord);
}

void NFS_THISCALL SliderControl::BindStorage(
    SliderControl* control, void* page, const char* name) {
    control->Bind(page, name);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050dea0, nfs::frontend::SliderControl::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0050dea0, nfs::frontend::SliderControl::DestroyStorage);
NFS_BIND_CODE(0x0050deb0, nfs::frontend::SliderControl::ValueStorage);
NFS_DIAGNOSTIC_CODE(0x0050deb0, nfs::frontend::SliderControl::ValueStorage);
NFS_BIND_CODE(0x0050dec0, nfs::frontend::SliderControl::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0050dec0, nfs::frontend::SliderControl::DeleteStorage);
NFS_BIND_CODE(0x0056c9f0, nfs::frontend::SliderControl::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x0056c9f0, nfs::frontend::SliderControl::InitializeStorage);
NFS_BIND_CODE(0x0056ca30, nfs::frontend::SliderControl::StepStorage);
NFS_DIAGNOSTIC_CODE(0x0056ca30, nfs::frontend::SliderControl::StepStorage);
NFS_BIND_CODE(0x0056cae0, nfs::frontend::SliderControl::BindAndConfigureStorage);
NFS_DIAGNOSTIC_CODE(0x0056cae0, nfs::frontend::SliderControl::BindAndConfigureStorage);
NFS_BIND_CODE(0x0056cb20, nfs::frontend::SliderControl::ConfigureStorage);
NFS_DIAGNOSTIC_CODE(0x0056cb20, nfs::frontend::SliderControl::ConfigureStorage);
NFS_BIND_CODE(0x0056cb70, nfs::frontend::SliderControl::UpdateGeometryStorage);
NFS_DIAGNOSTIC_CODE(0x0056cb70, nfs::frontend::SliderControl::UpdateGeometryStorage);
NFS_BIND_CODE(0x0056ccb0, nfs::frontend::SliderControl::SetHiddenStorage);
NFS_DIAGNOSTIC_CODE(0x0056ccb0, nfs::frontend::SliderControl::SetHiddenStorage);
NFS_BIND_CODE(0x0056cd20, nfs::frontend::SliderControl::SetValueStorage);
NFS_DIAGNOSTIC_CODE(0x0056cd20, nfs::frontend::SliderControl::SetValueStorage);
NFS_BIND_CODE(0x0056cd60, nfs::frontend::SliderControl::HighlightStorage);
NFS_DIAGNOSTIC_CODE(0x0056cd60, nfs::frontend::SliderControl::HighlightStorage);
NFS_BIND_CODE(0x0056cdb0, nfs::frontend::SliderControl::UnhighlightStorage);
NFS_DIAGNOSTIC_CODE(0x0056cdb0, nfs::frontend::SliderControl::UnhighlightStorage);
NFS_BIND_CODE(0x0056ce00, nfs::frontend::SliderControl::SetOriginStorage);
NFS_DIAGNOSTIC_CODE(0x0056ce00, nfs::frontend::SliderControl::SetOriginStorage);
NFS_BIND_CODE(0x0057f390, nfs::frontend::SliderControl::BindStorage);
NFS_DIAGNOSTIC_CODE(0x0057f390, nfs::frontend::SliderControl::BindStorage);
