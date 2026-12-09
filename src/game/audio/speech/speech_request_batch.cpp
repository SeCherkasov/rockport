#include "game/audio/speech/scheduled_speech_event.h"
#include "game/audio/speech/speech_request_batch.h"
#include "game/containers/partition_sort.h"
#include "game/memory/byte_memory.h"
#include "game/audio/speech/speechvectorprefix.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void ReleaseFromGlobal_4b1ce0(void* block);
}  // namespace nfs::audio



// 0x007142D0 -- drain the pending list at 0x009933AC and give its storage back.
//
// cdecl, no arguments, plain `ret`.  The `push ecx` at the head is not an
// argument of anything: it is MSVC taking four bytes of stack for one local,
// and the local is the slot the two list-insert calls below are handed the
// address of.
//
// The list is the usual three-word run: begin at 0x009933AC, end at 0x009933B0
// and the end of the allocation at 0x009933B4.  It is sorted whole
// (0x0070FBC0), walked once, and then handed back to the small-block pool at
// 0x00925B30 with the length measured from begin to the CAPACITY word and not
// to the end -- `ds:0x9933B4 - edi` at 0x0071436D.  Giving back the used length
// instead would return a shorter block than was taken, which is the mistake
// docs/RULES.md's first rule is about.
//
// The walk has one edge worth spelling out.  On answer -5 the entry is torn
// down, the tail of the run is moved down over it with the image's own memmove
// at 0x007C4840, the end word drops by one slot, and the cursor does NOT
// advance: the original jumps to 0x0071435A, which is the loop condition, and
// not to 0x00714354, which is the increment.  Advancing there would step over
// whatever moved into the hole.
//
// The second cursor, ebp, is the first one plus four throughout; it exists
// because the move needs the source, and it is kept in step here for the same
// reason.
//
// The end word is re-read at the top of every condition and again inside the
// erase: the calls in the body can grow or shrink the run.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Vector = ::nfs::audio::SpeechWordVectorPrefix;
using ::nfs::audio::SpeechSignedByteSpan;
using ::nfs::audio::SpeechWholeWordBytes;
using ::nfs::audio::SpeechNextWord;
using ::nfs::audio::SpeechPreviousWord;

// Each named slot belongs to the same vector. Reconstructing its base from
// the slot preserves the original labels and every late field reload.
inline Vector& VectorAt(unsigned fieldAddress, unsigned fieldOffset) {
    return *reinterpret_cast<Vector*>(fieldAddress - fieldOffset);
}

using PollFn = int(void* entry, int flag);
using RetainFn = void NFS_THISCALL(void* list, void** entry);
using ClassifyFn = int(void* entry, int flag);
using InsertFn = void NFS_THISCALL(void* list, void* owner, int flag,
                                   void** entry);
using ReleaseFn = void(void* entry);

inline constexpr auto kBegin = NFS_DATA_LOCATION(bss_009933A8, 0x4);
inline constexpr auto kEnd = NFS_DATA_LOCATION(bss_009933A8, 0x8);
inline constexpr auto kCapacity = NFS_DATA_LOCATION(bss_009933A8, 0xc);

}  // namespace

namespace {

// A borrowed pass over the shared pointer-word batch. The cursor is held only
// where the accepted operation held it; vector fields are read at each use.
class RequestBatchDrain {
public:
    bool PrepareSortedRun() {
        void** const first = VectorAt(NFS_LOCATION_ADDRESS(kBegin), offsetof(Vector, first)).first;
        if (first == nullptr) {
            return false;
        }

        void** const last = VectorAt(NFS_LOCATION_ADDRESS(kEnd), offsetof(Vector, last)).last;
        const int count =
            SpeechSignedByteSpan(last, first) >> 2;
        if (count == 0) {
            return false;
        }
        nfs::containers::PartitionSort::SortRequestWords(first, last, count);

        return true;
    }

    void VisitRequests() {
        cursor = VectorAt(NFS_LOCATION_ADDRESS(kBegin), offsetof(Vector, first)).first;
        if (cursor != VectorAt(NFS_LOCATION_ADDRESS(kEnd), offsetof(Vector, last)).last) {
            void** next = SpeechNextWord(cursor);
            for (;;) {
                // The entry is copied into the local before the guard because the
                // original stores it before the branch (0x00714326), and the local
                // is what the two insert calls below take the address of.
                void* entry = *cursor;
                if (At<unsigned char>(entry, 0x38) < 1) {
                    const int answer =
                        ::nfs::CodeAt<PollFn>(0x006fef90u)(entry, 0);
                    if (answer == -5) {
                        ::nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister(entry);
                        ::nfs::Named<ReleaseFn>(&::nfs::audio::ReleaseFromGlobal_4b1ce0)(entry);

                        const unsigned bytes = SpeechWholeWordBytes(
                            VectorAt(NFS_LOCATION_ADDRESS(kEnd), offsetof(Vector, last)).last, next);
                        ::nfs::memory::Copy(cursor, next, bytes);
                        VectorAt(NFS_LOCATION_ADDRESS(kEnd), offsetof(Vector, last)).last = SpeechPreviousWord(
                            VectorAt(NFS_LOCATION_ADDRESS(kEnd), offsetof(Vector, last)).last);

                        // No increment: the hole is refilled by the move above.
                        if (VectorAt(NFS_LOCATION_ADDRESS(kEnd), offsetof(Vector, last)).last == cursor) {
                            break;
                        }
                        continue;
                    }
                    if (answer == -2) {
                        if (::nfs::CodeAt<ClassifyFn>(0x0070c600u)(entry, 1) != 2) {
                            ::nfs::CodeAt<InsertFn>(0x00710670u)(
                                reinterpret_cast<void*>(NFS_AT(bss_00993390, 0x4)),
                                NFS_OBJ(bss_00993390, .field_08), 1, &entry);
                        }
                    } else {
                        ::nfs::CodeAt<RetainFn>(0x007136e0u)(
                            reinterpret_cast<void*>(NFS_AT(bss_009933BC)), &entry);
                    }
                }
                cursor = SpeechNextWord(cursor);
                next = SpeechNextWord(next);
                if (cursor == VectorAt(NFS_LOCATION_ADDRESS(kEnd), offsetof(Vector, last)).last) {
                    break;
                }
            }
            cursor = VectorAt(NFS_LOCATION_ADDRESS(kBegin), offsetof(Vector, first)).first;
        }

    }

    void ReleaseCapacity() {
        if (cursor != nullptr) {
            const unsigned bytes = SpeechWholeWordBytes(
                VectorAt(NFS_LOCATION_ADDRESS(kCapacity), offsetof(Vector, end)).end, cursor);
            ::nfs::memory::FastMemFree(
                ::nfs::memory::kFastMem, cursor, bytes, nullptr);
        }

    }

    void Reset() {
        VectorAt(NFS_LOCATION_ADDRESS(kBegin), offsetof(Vector, first)).first = nullptr;
        VectorAt(NFS_LOCATION_ADDRESS(kEnd), offsetof(Vector, last)).last = nullptr;
        VectorAt(NFS_LOCATION_ADDRESS(kCapacity), offsetof(Vector, end)).end = nullptr;
    }

private:
    void** cursor;
};

}  // namespace

void SpeechRequestBatch::Drain() {
    RequestBatchDrain batch;
    if (!batch.PrepareSortedRun()) return;
    batch.VisitRequests();
    batch.ReleaseCapacity();
    batch.Reset();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007142d0, nfs::audio::SpeechRequestBatch::Drain);
NFS_DIAGNOSTIC_CODE(0x007142d0, nfs::audio::SpeechRequestBatch::Drain);
