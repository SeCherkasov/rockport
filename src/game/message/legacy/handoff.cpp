#include "game/message/events/arena_storage.h"
#include "game/lua/state/value_stack.h"
#include "game/message/events/event_scratch.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

using nfs::message::EventScratch;

// Fourteen more recorders of the arena whose cursor lives at 0x00920390, and
// the ones that write nothing into the entry themselves. The head is the same
// head message/recorders.cpp already carries: the cursor is read, the size of
// the entry is added to it, the sum is stored back, and only then is the old
// value tested against zero. A spent arena therefore keeps climbing past its
// end and the entry is simply not written; that order is the original's.
//
// What is different here is that the payload is none of these functions'
// business. The entry is handed to a constructor belonging to its class --
// ecx is the entry -- and vtable, size and every field are written there. The
// constructors are still the game's, so they are reached with `OriginalAt`;
// none of the eleven is replaced by us.
//
// Three shapes, and they differ in what the constructor is given.
//
//   * five copies, ninety bytes each, entry 0x20 bytes. Two words out of the
//     message (+0x04 and +0x08) and the word at 0x0091F1B8 behind them. The
//     marker is read first, then +0x08, then +0x04, which is the order the
//     original pushes them in reverse.
//
//   * six copies, seventy-two bytes each, entry 0x10 bytes. The constructor
//     takes no arguments at all and the message is not read once; the
//     parameter stays in the signature because the tables these sit in --
//     0x008F5F40 and 0x008F6084 -- hand one to every slot.
//
//   * three copies, one hundred and fifty-three bytes each, entry 0x20 bytes.
//     These are the guarded half: 0x00605A50 is asked how many parameters the
//     message carries, the work happens only on two, and the answer is zero on
//     every path. The two parameters are read as numbers through 0x0060B060,
//     the second before the first, and the word at 0x0091F1B8 goes behind
//     them. Both 0x00605A50 and 0x0060B060 are ours already, so they are
//     called by name.
//
// The three shapes overlap: 0x006394D0, 0x006396B0 and 0x0063A3F0 are each the
// constructor of one unguarded recorder and of one guarded one. The first two
// arguments are words in the first case and floats in the second, which is why
// the two call types spell them differently; both put twelve bytes on the
// stack and both meet the `ret 0xc` the constructors end on.
//
// The exception frames are not reproduced. Their one job is to give the
// reserved bytes back on a throw this build cannot produce, and this arena has
// no way to take them back in any case. The word the original stores into its
// own frame -- the reserved pointer, kept there for that unwinding -- is not
// written either: it is never read back on any path that returns.

namespace nfs::message {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The cursor is advanced whatever it held, so the arithmetic is done on the
// integer rather than on the pointer: a null cursor plus a size is a value the
// original computes and stores, and pointer arithmetic from null is not
// something to hand the optimiser.
void* Reserve(unsigned size) {
    const unsigned cursor = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = cursor + size;
    return reinterpret_cast<void*>(cursor);
}

}  // namespace

// Two words of the message and the marker at 0x0091F1B8, into a 0x20 entry
// the constructor fills.
template <unsigned Construct>
void RecordTwoWordsThroughConstructor(void* message) {
    void* const entry = Reserve(0x20);
    if (entry == nullptr) {
        return;
    }
    using Build = void NFS_THISCALL(void* entry, unsigned first,
                                    unsigned second, unsigned marker);
    const unsigned marker = EventScratch::Word(EventScratch::Slot::SourceKey);
    const unsigned second = At<unsigned>(message, 0x8);
    const unsigned first = At<unsigned>(message, 0x4);
    CodeAt<Build>(Construct)(entry, first, second, marker);
}

// A 0x10 entry and a constructor that takes nothing. The message is not read.
template <unsigned Construct>
void RecordBareThroughConstructor(void*) {
    void* const entry = Reserve(0x10);
    if (entry == nullptr) {
        return;
    }
    using Build = void NFS_THISCALL(void* entry);
    CodeAt<Build>(Construct)(entry);
}

// The guarded shape: two parameters read as numbers, the marker behind them,
// a 0x20 entry, and zero given back whatever happens.
template <unsigned Construct>
int RecordTwoValuesThroughConstructor(void* message) {
    if (::nfs::lua::ValueStack::Count(
            static_cast<const ::nfs::lua::ValueStack*>(message)) != 2) {
        return 0;
    }
    void* const entry = Reserve(0x20);
    if (entry == nullptr) {
        return 0;
    }
    using Build = void NFS_THISCALL(void* entry, float first, float second,
                                    unsigned marker);
    const unsigned marker = EventScratch::Word(EventScratch::Slot::SourceKey);
    const float second = static_cast<::nfs::lua::ValueStack*>(message)->Number(2);
    const float first = static_cast<::nfs::lua::ValueStack*>(message)->Number(1);
    CodeAt<Build>(Construct)(entry, first, second, marker);
    return 0;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00639090,
            nfs::message::RecordTwoWordsThroughConstructor<0x00638fb0u>);
NFS_DIAGNOSTIC_CODE(0x00639090,
            nfs::message::RecordTwoWordsThroughConstructor<0x00638fb0u>);
NFS_BIND_CODE(0x006395b0,
            nfs::message::RecordTwoWordsThroughConstructor<0x006394d0u>);
NFS_DIAGNOSTIC_CODE(0x006395b0,
            nfs::message::RecordTwoWordsThroughConstructor<0x006394d0u>);
NFS_BIND_CODE(0x00639790,
            nfs::message::RecordTwoWordsThroughConstructor<0x006396b0u>);
NFS_DIAGNOSTIC_CODE(0x00639790,
            nfs::message::RecordTwoWordsThroughConstructor<0x006396b0u>);
NFS_BIND_CODE(0x00639e20,
            nfs::message::RecordTwoWordsThroughConstructor<0x00639d00u>);
NFS_DIAGNOSTIC_CODE(0x00639e20,
            nfs::message::RecordTwoWordsThroughConstructor<0x00639d00u>);
NFS_BIND_CODE(0x0063a4d0,
            nfs::message::RecordTwoWordsThroughConstructor<0x0063a3f0u>);
NFS_DIAGNOSTIC_CODE(0x0063a4d0,
            nfs::message::RecordTwoWordsThroughConstructor<0x0063a3f0u>);

NFS_BIND_CODE(0x0062c680, nfs::message::RecordBareThroughConstructor<0x00621cc0u>);
NFS_DIAGNOSTIC_CODE(0x0062c680, nfs::message::RecordBareThroughConstructor<0x00621cc0u>);
NFS_BIND_CODE(0x0062c760, nfs::message::RecordBareThroughConstructor<0x00621d60u>);
NFS_DIAGNOSTIC_CODE(0x0062c760, nfs::message::RecordBareThroughConstructor<0x00621d60u>);
NFS_BIND_CODE(0x0062d520, nfs::message::RecordBareThroughConstructor<0x0062d450u>);
NFS_DIAGNOSTIC_CODE(0x0062d520, nfs::message::RecordBareThroughConstructor<0x0062d450u>);
NFS_BIND_CODE(0x0062ebd0, nfs::message::RecordBareThroughConstructor<0x006235d0u>);
NFS_DIAGNOSTIC_CODE(0x0062ebd0, nfs::message::RecordBareThroughConstructor<0x006235d0u>);
NFS_BIND_CODE(0x00632370, nfs::message::RecordBareThroughConstructor<0x00625ad0u>);
NFS_DIAGNOSTIC_CODE(0x00632370, nfs::message::RecordBareThroughConstructor<0x00625ad0u>);

NFS_BIND_CODE(0x00639610,
            nfs::message::RecordTwoValuesThroughConstructor<0x006394d0u>);
NFS_DIAGNOSTIC_CODE(0x00639610,
            nfs::message::RecordTwoValuesThroughConstructor<0x006394d0u>);
NFS_BIND_CODE(0x006397f0,
            nfs::message::RecordTwoValuesThroughConstructor<0x006396b0u>);
NFS_DIAGNOSTIC_CODE(0x006397f0,
            nfs::message::RecordTwoValuesThroughConstructor<0x006396b0u>);
NFS_BIND_CODE(0x0063a530,
            nfs::message::RecordTwoValuesThroughConstructor<0x0063a3f0u>);
NFS_DIAGNOSTIC_CODE(0x0063a530,
            nfs::message::RecordTwoValuesThroughConstructor<0x0063a3f0u>);
