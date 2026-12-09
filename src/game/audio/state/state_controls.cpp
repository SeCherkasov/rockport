#include "game/audio/legacy/cstate_base.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
void* Next(void* control) {
    return *reinterpret_cast<void* const volatile*>(
        static_cast<unsigned char*>(control) + 4);
}
template<class Function>
Function* ControlMethod(void* control, unsigned offset) {
    void* const table = *reinterpret_cast<void* const volatile*>(control);
    return *reinterpret_cast<Function* const volatile*>(
        static_cast<unsigned char*>(table) + offset);
}
void IncrementControlCount(CSTATE_Base* self) {
    auto* const count = reinterpret_cast<volatile unsigned*>(&self->field_30);
    *count = *count + 1u;
}
}

void* NFS_THISCALL CSTATE_Base::FindControl(CSTATE_Base* self, int id) {
    void* control = static_cast<volatile CSTATE_Base*>(self)->field_20;
    while (control != nullptr) {
        using Descriptor = const unsigned* NFS_THISCALL(void*);
        const unsigned* const descriptor = ControlMethod<Descriptor>(control, 4)(control);
        const unsigned packed = *static_cast<const volatile unsigned*>(descriptor);
        if (((packed >> 4) & 0xfffu) == static_cast<unsigned>(id))
            return control;
        control = Next(control);
    }
    return nullptr;
}

void* NFS_THISCALL CSTATE_Base::FindByKind(CSTATE_Base* self, int kind) {
    void* control = static_cast<volatile CSTATE_Base*>(self)->field_20;
    while (control != nullptr) {
        const unsigned packed = *reinterpret_cast<const volatile unsigned*>(
            static_cast<unsigned char*>(control) + 0x20);
        if (((packed >> 4) & 0x7fu) == static_cast<unsigned>(kind))
            return control;
        control = Next(control);
    }
    return nullptr;
}

void* NFS_THISCALL CSTATE_Base::AddControl(CSTATE_Base* self, int id) {
    void* const found = FindControl(self, id);
    if (found != nullptr || id == -1)
        return found;

    auto* const fields = static_cast<volatile CSTATE_Base*>(self);
    // Native holds the owner before loading the control manager.
    void* const owner = fields->field_10;
    void* const manager = fields->field_c;
    using Create = void* NFS_THISCALL(void*, void*, int);
    void* const control = CodeAt<Create>(0x004e5870u)(manager, owner, id);
    using Attach = void NFS_THISCALL(void*, void*);
    ControlMethod<Attach>(control, 0x14)(control, self);

    void* tail = fields->field_20;
    if (tail == nullptr) {
        IncrementControlCount(self);
        fields->field_20 = control;
        return control;
    }
    // The native loop tests next, then reads it again to advance.
    while (Next(tail) != nullptr)
        tail = Next(tail);
    *reinterpret_cast<void* volatile*>(static_cast<unsigned char*>(tail) + 4) = control;
    IncrementControlCount(self);
    return control;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004d9150, nfs::audio::CSTATE_Base::FindControl);
NFS_DIAGNOSTIC_CODE(0x004d9150, nfs::audio::CSTATE_Base::FindControl);
NFS_BIND_CODE(0x004d92d0, nfs::audio::CSTATE_Base::FindByKind);
NFS_DIAGNOSTIC_CODE(0x004d92d0, nfs::audio::CSTATE_Base::FindByKind);
NFS_BIND_CODE(0x004eb8e0, nfs::audio::CSTATE_Base::AddControl);
NFS_DIAGNOSTIC_CODE(0x004eb8e0, nfs::audio::CSTATE_Base::AddControl);
