#include "game/anim/resources/symbol_registries.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/exit_registry.h"

namespace nfs::anim {
namespace {
using Registry = AnimationSymbolTables&();

template <Registry& Get>
void DestroyRegistry() {
    Get().Destroy();
}

template <Registry& Get>
int InitializeRegistry() {
    Get().Initialize();
    return runtime::ExitRegistry::RegisterAtExit(&DestroyRegistry<Get>);
}

AnimationSymbolTables* NFS_THISCALL InitializeSymbolTables(AnimationSymbolTables* tables) {
    tables->Initialize();
    return tables;
}

void NFS_THISCALL DestroySymbolTables(AnimationSymbolTables* tables) {
    tables->Destroy();
}
}  // namespace
}  // namespace nfs::anim

namespace nfs::audio {
void DestroyNameTable_88e0b0() {
    anim::AnimationSymbols::Destroy();
}
}  // namespace nfs::audio

namespace nfs::shape11 {
template <unsigned Base, unsigned Field, unsigned Count, unsigned Import>
void NFS_THISCALL FreeArrayAndClear(void* self) {
    static_assert(Base == 0x492540u && Field == 8u && Count == 4u && Import == 0x8ee4d4u);
    static_cast<anim::AnimationSymbolTable*>(self)->Destroy();
}
}  // namespace nfs::shape11

NFS_BIND_CODE(0x004a9140, nfs::anim::InitializeSymbolTables);
NFS_DIAGNOSTIC_CODE(0x004a9140, nfs::anim::InitializeSymbolTables);
NFS_BIND_CODE(0x004a9170, nfs::anim::InitializeSymbolTables);
NFS_DIAGNOSTIC_CODE(0x004a9170, nfs::anim::InitializeSymbolTables);
NFS_BIND_CODE(0x004aa0c0, nfs::anim::DestroySymbolTables);
NFS_DIAGNOSTIC_CODE(0x004aa0c0, nfs::anim::DestroySymbolTables);
NFS_BIND_CODE(0x004a8fb0, nfs::anim::DestroySymbolTables);
NFS_DIAGNOSTIC_CODE(0x004a8fb0, nfs::anim::DestroySymbolTables);
NFS_BIND_CODE(0x00885220, nfs::anim::InitializeRegistry<nfs::anim::AnimationSymbolTables::ObjectRegistry>);
NFS_DIAGNOSTIC_CODE(0x00885220, nfs::anim::InitializeRegistry<nfs::anim::AnimationSymbolTables::ObjectRegistry>);
NFS_BIND_CODE(0x00885240, nfs::anim::InitializeRegistry<nfs::anim::AnimationSymbolTables::LoaderRegistry>);
NFS_DIAGNOSTIC_CODE(0x00885240, nfs::anim::InitializeRegistry<nfs::anim::AnimationSymbolTables::LoaderRegistry>);
NFS_BIND_CODE(0x0088e100, nfs::anim::DestroyRegistry<nfs::anim::AnimationSymbolTables::ObjectRegistry>);
NFS_DIAGNOSTIC_CODE(0x0088e100, nfs::anim::DestroyRegistry<nfs::anim::AnimationSymbolTables::ObjectRegistry>);
NFS_BIND_CODE(0x0088e0f0, nfs::anim::DestroyRegistry<nfs::anim::AnimationSymbolTables::LoaderRegistry>);
NFS_DIAGNOSTIC_CODE(0x0088e0f0, nfs::anim::DestroyRegistry<nfs::anim::AnimationSymbolTables::LoaderRegistry>);
NFS_BIND_CODE(0x0088e0b0, nfs::audio::DestroyNameTable_88e0b0);
NFS_DIAGNOSTIC_CODE(0x0088e0b0, nfs::audio::DestroyNameTable_88e0b0);
NFS_BIND_CODE(0x004a2890, nfs::shape11::FreeArrayAndClear<0x492540u, 0x8u, 0x4u, 0x8ee4d4u>);
NFS_DIAGNOSTIC_CODE(0x004a2890, nfs::shape11::FreeArrayAndClear<0x492540u, 0x8u, 0x4u, 0x8ee4d4u>);
