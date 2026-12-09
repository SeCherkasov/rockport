#include "game/runtime/flow/manager.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/sim/registered_interface.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
}  // namespace nfs::race



// MarkMissing, zFe.obj.


namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using AnswerOneFn = void* NFS_THISCALL(void*, void*);             // ret 4

}  // namespace

// 0x0054ECE0 (ret 4). Raise the byte at self+index+2 unless a chain of five
// questions all answer yes. The chain is the original's, virtual calls
// included: the object at 0x0092D87C is asked for a handle through its second
// slot, the registry at 0x0091E000 turns it into a record, and the record's
// slot 0x20 is asked twice -- once for the object 0x004B7B40 fetches from,
// once with the caller's own argument slot as the output buffer, which is what
// the original reuses it for.
void FEManager::MarkMissingController(FEManager* manager, int index) {
    using AskFn = void* NFS_THISCALL(void*);
    using TestFn = unsigned char NFS_THISCALL(void*);
    if (index == -1) {
        return;
    }
    bool ok = false;
    if (NFS_OBJ(publishedGameFlow, .state) == 6u) {
        const unsigned flags = At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c);
        if (((flags >> 3) & 1u) != 0u || ((flags >> 6) & 1u) != 0u) {
            void* const source =
                Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u
                    ? *reinterpret_cast<void**>(Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)))
                    : nullptr;
            void* const* const sourceTable =
                *reinterpret_cast<void* const* const*>(source);
            void* const handle =
                reinterpret_cast<AskFn*>(sourceTable[1])(source);
            if (handle != nullptr) {
                void* const record = ::nfs::CodeAt<AnswerOneFn>(0x005e8b20u)(
                    Global<void*>(::nfs::race::PublishedRaceStatus::Address()), handle);
                if (record != nullptr) {
                    void* const holder = ::nfs::CodeAt<void* NFS_THISCALL(void*)>(0x0041eba0u)(record);
                    void* const* const holderTable =
                        *reinterpret_cast<void* const* const*>(holder);
                    void* const owner =
                        reinterpret_cast<AskFn*>(holderTable[8])(holder);
                    void* const* const ownerTable =
                        *reinterpret_cast<void* const* const*>(owner);
                    if (reinterpret_cast<AskFn*>(ownerTable[8])(owner) !=
                        nullptr) {
                        void* out = nullptr;
                        void* const from =
                            reinterpret_cast<AskFn*>(ownerTable[8])(owner);
                        if (static_cast<::nfs::sim::RegisteredInterface*>(from)->FindAndPublishKey(
                            sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::Countdown>(), &out) != 0) {
                            void* const* const outTable =
                                *reinterpret_cast<void* const* const*>(out);
                            if (reinterpret_cast<TestFn*>(outTable[2])(out) !=
                                0) {
                                ok = true;
                            }
                        }
                    }
                }
            }
        }
    }
    if (!ok) {
        *reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned>(manager) + static_cast<unsigned>(index) + 2u) = 1;
    }
}

}  // namespace nfs::frontend

