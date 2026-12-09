#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/sim/cinematic_storage.h"
#include "game/sim/original_data/objects.h"
#include "game/sim/cinematic_interfaces.h"
#include "game/sim/interface_registry.h"

#include "core/opaque.h"
#include "game/memory/runtime_memory.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
namespace {
void Register(RegisteredInterface& link, void* registry, unsigned key) {
    link.table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    link.registry = registry;
    static_cast<InterfaceRegistry*>(registry)->Insert(key, &link);
}
unsigned char ReadFlags(const volatile unsigned& flags) {
    return *reinterpret_cast<const volatile unsigned char*>(&flags);
}
}  // namespace
unsigned CinematicInterface::Key() { return CodeAddress(0x00445660u); }
unsigned SequencerContextInterface::Key() { return CodeAddress(0x00668440u); }

CinematicInterface* CinematicInterface::Initialize(void* storage, void* registry) {
    auto* const link = static_cast<CinematicInterface*>(storage);
    Register(*link, registry, Key());
    const unsigned address = Opaque(reinterpret_cast<unsigned>(link));
    *reinterpret_cast<void* volatile*>(::nfs::sim::CinematicDirectorAddress()) =
        reinterpret_cast<void*>(address + 8u != 0u ? address : 0u);
    link->table = NFS_AT(simPublishedInterfaceTables,
        __builtin_offsetof(::nfs::copy::SimPublishedInterfaceTables, cinematic));
    return link;
}
SequencerContextInterface* SequencerContextInterface::Initialize(void* storage, void* registry) {
    auto* const link = static_cast<SequencerContextInterface*>(storage);
    Register(*link, registry, Key());
    link->table = NFS_AT(cinematicEnrollmentDispatch);
    return link;
}
void* CinematicInterface::Release() {
    *reinterpret_cast<void* volatile*>(::nfs::sim::CinematicDirectorAddress()) = nullptr;
    return RegisteredInterface::Release();
}
void* SequencerContextInterface::Release() { return RegisteredInterface::Release(); }
CinematicInterface* CinematicInterface::Delete(unsigned flags) {
    volatile unsigned ownFlags = flags;
    return DeleteArgument(ownFlags);
}
SequencerContextInterface* SequencerContextInterface::Delete(unsigned flags) {
    volatile unsigned ownFlags = flags;
    return DeleteArgument(ownFlags);
}
CinematicInterface* CinematicInterface::DeleteArgument(const volatile unsigned& flags) {
    Release();
    if ((ReadFlags(flags) & 1u) != 0u) memory::runtime::Release(this);
    return this;
}
SequencerContextInterface* SequencerContextInterface::DeleteArgument(const volatile unsigned& flags) {
    Release();
    if ((ReadFlags(flags) & 1u) != 0u) memory::runtime::Release(this);
    return this;
}
}  // namespace nfs::sim
