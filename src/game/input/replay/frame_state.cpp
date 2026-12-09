#include "game/runtime/flow/manager.h"
#include "game/math/scalar/random_state.h"
#include "game/sim/object_index_storage.h"
#include "game/input/replay/session.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/dead/objects.h"

namespace nfs::sweep22 {
int NFS_THISCALL SumPageHashes_585680(void* self);
}

namespace nfs::replay {
namespace {
template<class T> T& At(const void* object, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using MeasureFn = const void*(NFS_THISCALL*)(void*);
}

void VerifyFrameState() {
    auto& session = CurrentSession();
    auto& randomState = ::nfs::math::RandomSeed();
    if (session.IsRecording()) {
        session.Record(randomState, 0x20, 0xa);
    } else {
        if (!session.IsPlaying()) return;
        randomState = session.Read(0x20, 0xa);
    }
    // 0x006614BC. The end is rebuilt from the globals every turn; the cursor
    // is not.
    void** cursor = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(0u)));
    void** end = cursor + Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u)));
    unsigned total = 0;
    while (cursor != end) {
        void* const item = *cursor;
        const void* const measured =
            At<MeasureFn>(At<void*>(item, 0x0), 0xc)(item);

        void** const base = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(0u)));
        total += static_cast<unsigned short>(At<unsigned short>(measured, 0x8) +
                                             At<unsigned short>(measured, 0x4) +
                                             At<unsigned short>(measured, 0x0));
        ++cursor;
        end = base + Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u)));
    }

    // 0x006614FF.
    const unsigned counted = static_cast<unsigned>(sweep22::SumPageHashes_585680(NFS_OBJ(bss_0091D21C)));
    unsigned held = ::nfs::math::RandomSeed();
    if (static_cast<int>(NFS_OBJ(publishedGameFlow, .state)) == 6) {
        held = 0;
    }
    const unsigned saved = NFS_OBJ(bss_00925968);


    session.VerifyCounters(total, counted, held, saved);
    if (BenchEnabled()) BenchFrameBoundary();
}

void ServiceReplayFlush() {
    auto& requested = Global<unsigned>(NFS_AT(bss_009258CC));
    if (requested == 0) return;
    CurrentSession().Flush();
    requested = 0;
    // Original 462520 is an empty refresh hook with no remaining operation.
}
}  // namespace nfs::replay

namespace nfs::race {
void VerifyJoylogChecksum() { replay::VerifyFrameState(); }
}
namespace nfs::dead {
void Flush_660950() { replay::ServiceReplayFlush(); }
}
NFS_BIND_CODE(0x00661490, nfs::race::VerifyJoylogChecksum);
NFS_DIAGNOSTIC_CODE(0x00661490, nfs::race::VerifyJoylogChecksum);
NFS_BIND_CODE(0x00660950, nfs::dead::Flush_660950);
NFS_DIAGNOSTIC_CODE(0x00660950, nfs::dead::Flush_660950);
