#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/two_stage_slider.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}

namespace nfs::frontend {
void ClearSubtree(void* node);
void MarkSubtree(void* node);

namespace {
long double Load(const volatile float& value) {
    long double result;
    asm volatile("flds %1" : "=t"(result) : "m"(value) : "memory");
    return result;
}

long double Wide(unsigned word) {
    const float value = __builtin_bit_cast(float, word);
    return Load(value);
}

void Store(volatile float& destination, long double value) {
    asm volatile("fstps %0" : "=m"(destination) : "t"(value) : "st", "memory");
}
}  // namespace

// 0x56CE70 and its bind/configure caller transport the physical EAX word.
// Keeping the six-word pipeline together preserves the last FCOM's live ST0,
// FNSTSW-before-FSTP, and the step word's high half. The public API is void.
unsigned TwoStageSlider::ConfigureBorrowed(volatile unsigned* words) {
    unsigned result;
    asm volatile(
        "flds 12(%2)\n\t"
        "mov 4(%2), %%eax\n\t"
        "fcomps 0(%2)\n\t"
        "mov 0(%2), %%edx\n\t"
        "mov %%eax, 0x1c(%1)\n\t"
        "mov %%edx, 0x20(%1)\n\t"
        "fnstsw %%ax\n\t"
        "test $0x41, %%ah\n\t"
        "jnz .Lprimary_lower%=\n\t"
        "flds 12(%2)\n\t"
        "jmp .Lprimary_upper%=\n\t"
        ".Lprimary_lower%=:\n\t"
        "flds 0(%2)\n\t"
        ".Lprimary_upper%=:\n\t"
        "fcoms 4(%2)\n\t"
        "fnstsw %%ax\n\t"
        "test $0x05, %%ah\n\t"
        "jnp .Lprimary_store%=\n\t"
        "fstp %%st(0)\n\t"
        "flds 4(%2)\n\t"
        ".Lprimary_store%=:\n\t"
        "mov 8(%2), %%eax\n\t"
        "fsts 0x28(%1)\n\t"
        "mov 20(%2), %%edx\n\t"
        "fstps 0x2c(%1)\n\t"
        "flds 0(%2)\n\t"
        "mov %%eax, 0x30(%1)\n\t"
        "fcomps 16(%2)\n\t"
        "mov %%edx, 0x34(%1)\n\t"
        "fnstsw %%ax\n\t"
        "test $0x41, %%ah\n\t"
        "jnz .Lsecondary_incoming%=\n\t"
        "flds 0(%2)\n\t"
        "jmp .Lsecondary_upper%=\n\t"
        ".Lsecondary_incoming%=:\n\t"
        "flds 16(%2)\n\t"
        ".Lsecondary_upper%=:\n\t"
        "fcoms 4(%2)\n\t"
        "fnstsw %%ax\n\t"
        "test $0x05, %%ah\n\t"
        "jp .Lsecondary_clamped%=\n\t"
        "fstps 0x40(%1)\n\t"
        "jmp .Lconfigure_done%=\n\t"
        ".Lsecondary_clamped%=:\n\t"
        "mov 4(%2), %%eax\n\t"
        "fstp %%st(0)\n\t"
        "mov %%eax, 0x40(%1)\n\t"
        ".Lconfigure_done%=:\n\t"
        : "=&a"(result)
        : "r"(this), "r"(words)
        : "edx", "cc", "st", "memory");
    return result;
}

// 0x56CE44 reloads the six configuration words only after the bind callback.
unsigned TwoStageSlider::BindAndConfigureBorrowed(volatile unsigned* words) {
    auto* const fields = static_cast<volatile TwoStageSlider*>(this);
    const unsigned page = words[0];
    const unsigned name = words[1];
    const auto bind = fields->Dispatch().control.bind;
    bind(this, reinterpret_cast<void*>(page), reinterpret_cast<const char*>(name));

    const unsigned scale = words[7];
    const unsigned secondary = words[6];
    const auto configure = fields->Dispatch().configure;
    const unsigned value = words[5];
    const unsigned step = words[4];
    const unsigned upper = words[3];
    const unsigned lower = words[2];
    return configure(this, lower, upper, step, value, secondary, scale);
}

void TwoStageSlider::Initialize() {
    control.Initialize();
    static_cast<volatile TwoStageSlider*>(this)->control.table =
        NFS_AT(rdata_0089B070, 0x28);
}

void TwoStageSlider::Destroy() {
    control.Destroy();
}

TwoStageSlider* TwoStageSlider::Delete(unsigned flags) {
    return DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}

TwoStageSlider* TwoStageSlider::DeleteBorrowed(
    const volatile unsigned char* flags) {
    Destroy();
    // 0x50DF58 reads the original low byte after the base table publication.
    if ((*flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(this);
    }
    return this;
}

void TwoStageSlider::SetSecondaryValue(unsigned word) {
    SetSecondaryValueBorrowed(reinterpret_cast<volatile unsigned*>(&word));
}

void TwoStageSlider::SetSecondaryValueBorrowed(volatile unsigned* word) {
    auto* const fields = static_cast<volatile TwoStageSlider*>(this);
    const long double lower = Load(fields->control.lower);
    const long double incoming = Wide(*word);
    long double selected = lower;
    if (incoming > lower) {
        selected = Wide(*word);
    }
    const unsigned upperWord = fields->control.upperWord;
    // 0x50DF29 publishes the upper word through the incoming S4 cell.
    *word = upperWord;
    if (selected < Wide(*word)) {
        Store(fields->secondaryValue, selected);
    } else {
        fields->secondaryWord = *word;
    }
}

void TwoStageSlider::Bind(void* page, const char* name) {
    void* const volatile heldPage = page;
    const char* const volatile heldName = name;
    control.Bind(heldPage, heldName);
    if (heldPage == nullptr || heldName == nullptr) {
        return;
    }
    const unsigned key = ::nfs::str::HashFormatted(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1034)), heldName);
    static_cast<volatile TwoStageSlider*>(this)->secondBar =
        FEPackage::FindCurrentObjectByHash(static_cast<const char*>(heldPage), key, FEObjectKind::Image);
}

void TwoStageSlider::SetHidden(char hidden) {
    const volatile char heldHidden = hidden;
    control.SetHidden(heldHidden);
    auto* const fields = static_cast<volatile TwoStageSlider*>(this);
    if (heldHidden != 0) {
        ClearSubtree(fields->secondBar);
    } else {
        MarkSubtree(fields->secondBar);
    }
}

void TwoStageSlider::Configure(
    unsigned lowerWord, unsigned upperWord, unsigned stepWord,
    unsigned valueWord, unsigned secondaryWord, unsigned scaleWord) {
    unsigned words[] = {
        lowerWord, upperWord, stepWord, valueWord, secondaryWord, scaleWord};
    ConfigureBorrowed(words);
}

void TwoStageSlider::BindAndConfigure(
    unsigned pageWord, unsigned nameWord, unsigned lowerWord, unsigned upperWord,
    unsigned stepWord, unsigned valueWord, unsigned secondaryWord,
    unsigned scaleWord) {
    unsigned words[] = {
        pageWord, nameWord, lowerWord, upperWord, stepWord, valueWord,
        secondaryWord, scaleWord};
    BindAndConfigureBorrowed(words);
}

TwoStageSlider* NFS_THISCALL TwoStageSlider::InitializeStorage(
    TwoStageSlider* self) {
    self->Initialize();
    return self;
}

void NFS_THISCALL TwoStageSlider::DestroyStorage(TwoStageSlider* self) {
    self->Destroy();
}

TwoStageSlider* NFS_THISCALL TwoStageSlider::DeleteStorage(
    TwoStageSlider* self, unsigned flags) {
    return self->DeleteBorrowed(
        reinterpret_cast<const volatile unsigned char*>(&flags));
}

void NFS_THISCALL TwoStageSlider::SetSecondaryValueStorage(
    TwoStageSlider* self, unsigned valueWord) {
    self->SetSecondaryValueBorrowed(
        reinterpret_cast<volatile unsigned*>(&valueWord));
}

void NFS_THISCALL TwoStageSlider::BindStorage(
    TwoStageSlider* self, void* page, const char* name) {
    self->Bind(page, name);
}

void NFS_THISCALL TwoStageSlider::SetHiddenStorage(
    TwoStageSlider* self, char hidden) {
    self->SetHidden(hidden);
}

unsigned NFS_THISCALL TwoStageSlider::ConfigureStorage(
    TwoStageSlider* self, unsigned lowerWord, unsigned, unsigned, unsigned,
    unsigned, unsigned) {
    return self->ConfigureBorrowed(
        reinterpret_cast<volatile unsigned*>(&lowerWord));
}

unsigned NFS_THISCALL TwoStageSlider::BindAndConfigureStorage(
    TwoStageSlider* self, unsigned pageWord, unsigned, unsigned, unsigned,
    unsigned, unsigned, unsigned, unsigned) {
    return self->BindAndConfigureBorrowed(
        reinterpret_cast<volatile unsigned*>(&pageWord));
}

void NFS_THISCALL TwoStageSlider::UpdateGeometryStorage(TwoStageSlider* self) {
    self->UpdateGeometry();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050dee0, nfs::frontend::TwoStageSlider::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x0050dee0, nfs::frontend::TwoStageSlider::InitializeStorage);
NFS_BIND_CODE(0x0050df00, nfs::frontend::TwoStageSlider::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0050df00, nfs::frontend::TwoStageSlider::DestroyStorage);
NFS_BIND_CODE(0x0050df10, nfs::frontend::TwoStageSlider::SetSecondaryValueStorage);
NFS_DIAGNOSTIC_CODE(0x0050df10, nfs::frontend::TwoStageSlider::SetSecondaryValueStorage);
NFS_BIND_CODE(0x0050df50, nfs::frontend::TwoStageSlider::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0050df50, nfs::frontend::TwoStageSlider::DeleteStorage);
NFS_BIND_CODE(0x0056ce30, nfs::frontend::TwoStageSlider::BindAndConfigureStorage);
NFS_DIAGNOSTIC_CODE(0x0056ce30, nfs::frontend::TwoStageSlider::BindAndConfigureStorage);
NFS_BIND_CODE(0x0056ce70, nfs::frontend::TwoStageSlider::ConfigureStorage);
NFS_DIAGNOSTIC_CODE(0x0056ce70, nfs::frontend::TwoStageSlider::ConfigureStorage);
NFS_BIND_CODE(0x0056cf00, nfs::frontend::TwoStageSlider::SetHiddenStorage);
NFS_DIAGNOSTIC_CODE(0x0056cf00, nfs::frontend::TwoStageSlider::SetHiddenStorage);
NFS_BIND_CODE(0x0056cf40, nfs::frontend::TwoStageSlider::UpdateGeometryStorage);
NFS_DIAGNOSTIC_CODE(0x0056cf40, nfs::frontend::TwoStageSlider::UpdateGeometryStorage);
NFS_BIND_CODE(0x0057f440, nfs::frontend::TwoStageSlider::BindStorage);
NFS_DIAGNOSTIC_CODE(0x0057f440, nfs::frontend::TwoStageSlider::BindStorage);
