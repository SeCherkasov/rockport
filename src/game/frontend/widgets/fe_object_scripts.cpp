#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
template <class T>
T Read(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value,
                     reinterpret_cast<const void*>(
                         reinterpret_cast<unsigned>(base) + offset),
                     sizeof value);
    return value;
}
void ResetScriptTime(void* script) {
    *reinterpret_cast<volatile unsigned*>(
        reinterpret_cast<unsigned>(script) + 0x10u) = 0;
}
}  // namespace

void* FEObject::FindScript(const void* key) const {
    return FindScriptBorrowed(&key);
}

void* FEObject::FindScriptBorrowed(const void* const volatile* key) const {
    void* script = static_cast<const volatile FEObject*>(this)->scripts;
    if (script != nullptr) {
        const void* const wanted = *key;
        do {
            if (Read<const void*>(script, 0x30) == wanted) {
                break;
            }
            script = Read<void*>(script, 4);
        } while (script != nullptr);
    }
    return script;
}

void* FEObject::MakeScriptCurrent(void* script, char force) {
    auto* const fields = static_cast<volatile FEObject*>(this);
    if (force == 0 && script == fields->currentScript) {
        return script;
    }
    fields->currentScript = script;
    if (script != nullptr) {
        ApplyCurrentTrackOffsets();
    }
    // Track callbacks may publish a different current script.
    void* const current = fields->currentScript;
    ResetScriptTime(current);
    return current;
}

void* FEObject::SetScript(unsigned hash, unsigned char force) {
    return SetScriptBorrowed(&hash, &force);
}

void* FEObject::SetScriptBorrowed(
    const volatile unsigned* hash, const volatile unsigned char* force) {
    void* script = static_cast<volatile FEObject*>(this)->scripts;
    if (script != nullptr) {
        const unsigned wanted = *hash;
        while (Read<unsigned>(script, 0x30) != wanted) {
            script = Read<void*>(script, 4);
            if (script == nullptr) {
                break;
            }
        }
    }
    return MakeScriptCurrent(script, static_cast<char>(*force));
}

unsigned FEObject::SetCurrentScript(void* script) {
    static_cast<volatile FEObject*>(this)->currentScript = script;
    if (script != nullptr) {
        return ApplyCurrentTrackOffsets();
    }
    return 0;
}

void* NFS_THISCALL FEObject::FindScriptStorage(FEObject* object, const void* key) {
    return object->FindScriptBorrowed(&key);
}

void* NFS_THISCALL FEObject::MakeScriptCurrentStorage(
    FEObject* object, void* script, char force) {
    const char heldForce = *static_cast<const volatile char*>(&force);
    void* const heldScript = *static_cast<void* const volatile*>(&script);
    return object->MakeScriptCurrent(heldScript, heldForce);
}

void* NFS_THISCALL FEObject::SetScriptStorage(
    FEObject* object, unsigned hash, unsigned force) {
    return object->SetScriptBorrowed(
        &hash, reinterpret_cast<const volatile unsigned char*>(&force));
}

unsigned NFS_THISCALL FEObject::SetCurrentScriptStorage(
    FEObject* object, void* script) {
    return object->SetCurrentScript(script);
}

unsigned NFS_THISCALL FEObject::ApplyCurrentTrackOffsetsStorage(FEObject* object) {
    return object->ApplyCurrentTrackOffsets();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b1360, nfs::frontend::FEObject::FindScriptStorage);
NFS_DIAGNOSTIC_CODE(0x005b1360, nfs::frontend::FEObject::FindScriptStorage);
NFS_BIND_CODE(0x005b8400, nfs::frontend::FEObject::MakeScriptCurrentStorage);
NFS_DIAGNOSTIC_CODE(0x005b8400, nfs::frontend::FEObject::MakeScriptCurrentStorage);
NFS_BIND_CODE(0x005bc160, nfs::frontend::FEObject::SetScriptStorage);
NFS_DIAGNOSTIC_CODE(0x005bc160, nfs::frontend::FEObject::SetScriptStorage);
NFS_BIND_CODE(0x005b7dc0, nfs::frontend::FEObject::SetCurrentScriptStorage);
NFS_DIAGNOSTIC_CODE(0x005b7dc0, nfs::frontend::FEObject::SetCurrentScriptStorage);
NFS_BIND_CODE(0x005b7c30, nfs::frontend::FEObject::ApplyCurrentTrackOffsetsStorage);
NFS_DIAGNOSTIC_CODE(0x005b7c30, nfs::frontend::FEObject::ApplyCurrentTrackOffsetsStorage);
