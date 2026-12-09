#include "game/sim/original_data/objects.h"
#include "game/sim/manager_interfaces.h"
#include "game/sim/interface_registry.h"

#include "game/memory/runtime_memory.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
namespace {
void Register(RegisteredInterface& link, void* registry, unsigned key) {
    link.table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    link.registry = registry;
    static_cast<InterfaceRegistry*>(registry)->Insert(key, &link);
}
void Publish(GameStateInterface* link) {
    const unsigned inner = reinterpret_cast<unsigned>(link) + 8u;
    *reinterpret_cast<void* volatile*>(NFS_AT(bss_0092C678)) =
        reinterpret_cast<void*>(inner != 0u ? inner - 8u : 0u);
}
unsigned char ReadFlags(const volatile unsigned& flags) {
    return *reinterpret_cast<const volatile unsigned char*>(&flags);
}
}  // namespace
unsigned TimeManagerInterface::Key() { return CodeAddress(0x006e8280u); }
unsigned StateManagerInterface::Key() { return CodeAddress(0x006200e0u); }
unsigned GameStateInterface::Key() { return CodeAddress(0x006e9970u); }
TimeManagerInterface* TimeManagerInterface::Initialize(void* storage, void* registry) {
    auto* const link = static_cast<TimeManagerInterface*>(storage);
    Register(*link, registry, Key());
    link->table = NFS_AT(rdata_008B03CC, 0x20u);
    return link;
}
StateManagerInterface* StateManagerInterface::Initialize(void* storage, void* registry) {
    auto* const link = static_cast<StateManagerInterface*>(storage);
    Register(*link, registry, Key());
    link->table = NFS_AT(rdata_008B03CC, 0x28u);
    return link;
}
GameStateInterface* GameStateInterface::Initialize(void* storage, void* registry) {
    auto* const link = static_cast<GameStateInterface*>(storage);
    Register(*link, registry, Key());
    Publish(link);
    link->table = NFS_AT(simPublishedInterfaceTables,
        __builtin_offsetof(::nfs::copy::SimPublishedInterfaceTables, gameState));
    return link;
}
void* TimeManagerInterface::Release() { return RegisteredInterface::Release(); }
void* StateManagerInterface::Release() { return RegisteredInterface::Release(); }
void* GameStateInterface::Release() {
    *reinterpret_cast<void* volatile*>(NFS_AT(bss_0092C678)) = nullptr;
    return RegisteredInterface::Release();
}
void NFS_THISCALL TimeManagerInterface::ReleaseStorage(void* storage) {
    static_cast<TimeManagerInterface*>(storage)->Release();
}
void NFS_THISCALL StateManagerInterface::ReleaseStorage(void* storage) {
    static_cast<StateManagerInterface*>(storage)->Release();
}
void NFS_THISCALL GameStateInterface::ReleaseStorage(void* storage) {
    static_cast<GameStateInterface*>(storage)->Release();
}
TimeManagerInterface* TimeManagerInterface::Delete(unsigned flags) {
    volatile unsigned ownFlags = flags;
    return DeleteArgument(ownFlags);
}
StateManagerInterface* StateManagerInterface::Delete(unsigned flags) {
    volatile unsigned ownFlags = flags;
    return DeleteArgument(ownFlags);
}
GameStateInterface* GameStateInterface::Delete(unsigned flags) {
    volatile unsigned ownFlags = flags;
    return DeleteArgument(ownFlags);
}
TimeManagerInterface* TimeManagerInterface::DeleteArgument(const volatile unsigned& flags) {
    Release();
    if ((ReadFlags(flags) & 1u) != 0u) memory::runtime::Release(this);
    return this;
}
StateManagerInterface* StateManagerInterface::DeleteArgument(const volatile unsigned& flags) {
    Release();
    if ((ReadFlags(flags) & 1u) != 0u) memory::runtime::Release(this);
    return this;
}
GameStateInterface* GameStateInterface::DeleteArgument(const volatile unsigned& flags) {
    Release();
    if ((ReadFlags(flags) & 1u) != 0u) memory::runtime::Release(this);
    return this;
}
}  // namespace nfs::sim
