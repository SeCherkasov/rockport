#include "game/frontend/scripts/fekeytrack.h"
#include "game/frontend/scripts/script_events.h"
#include "game/frontend/scripts/script_lifetime_internal.h"

#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
namespace script_lifetime {
void CopyEvents(FEScript* destination, FEScript* source) {
    void* const events = Offset(destination, 0x24);
    FEEventArray::Resize(&destination->EventStorage(), At<unsigned>(source, 0x24));
    const unsigned count = At<unsigned>(events, 0);
    const void* input = At<void*>(source, 0x28);
    void* output = At<void*>(events, 4);
    // Native wraps count*12 before REP's DWORD count. Forward overlap and
    // unaligned words are part of this storage copy, not memcpy's contract.
    unsigned words = (count * 12u) >> 2;
    asm volatile("rep movsl" : "+S"(input), "+D"(output), "+c"(words)
                 :: "memory", "cc");
}

namespace {
unsigned PackedTrackWord(void* track) {
    // The high byte belongs to the destination until the following byte-7
    // store. Capture native storage bits without a C++ indeterminate-word read.
    unsigned word;
    asm volatile("movl %1,%0" : "=r"(word)
                 : "m"(At<unsigned>(track, 4)) : "memory");
    return word;
}

struct ScriptCopy {
    Credits credits;
    ScriptCopyPacket* incoming;
};

void BorrowTrack(FEScript* destination, FEScript* source, unsigned offset,
                 ScriptCopyPacket& incoming) {
    // The arrays may alias their owners: reload them at each native byte
    // boundary, and retain the paired pointers only for the seven-word run.
    for (unsigned byte = 0; byte != 4; ++byte) {
        void* const from = Offset(At<void*>(source, 0x20), offset);
        const unsigned char value = At<unsigned char>(from, byte);
        void* const to = Offset(At<void*>(destination, 0x20), offset);
        At<unsigned char>(to, byte) = value;
    }
    void* from = Offset(At<void*>(source, 0x20), offset);
    const unsigned packed = PackedTrackWord(from);
    void* to = Offset(At<void*>(destination, 0x20), offset);
    const unsigned old = PackedTrackWord(to);
    At<unsigned>(to, 4) = old ^ ((packed ^ old) & 0x00ffffffu);
    from = Offset(At<void*>(source, 0x20), offset);
    const unsigned char index = At<unsigned char>(from, 7);
    to = Offset(At<void*>(destination, 0x20), offset);
    At<unsigned char>(to, 7) = index;

    from = Offset(At<void*>(source, 0x20), offset);
    to = Offset(At<void*>(destination, 0x20), offset);
    for (unsigned word = 0xc; word != 0x28; word += 4) {
        const unsigned value = At<unsigned>(from, word);
        At<unsigned>(to, word) = value;
    }
    void* const holder = Offset(At<void*>(source, 0x20), offset + 0x28u);
    void* const destinationHolder = Offset(At<void*>(destination, 0x20),
                                           offset + 0x28u);
    incoming.sourceOrHolder = reinterpret_cast<unsigned>(holder);
    if (holder != nullptr) {
        unsigned borrowedHolder = reinterpret_cast<unsigned>(holder);
        if (At<unsigned char>(destinationHolder, 4) == 0) {
            FERefList::Clear(static_cast<FERefList*>(destinationHolder));
            // 5C2F2C reloads the original first argument after EmptyHolder.
            borrowedHolder = incoming.sourceOrHolder;
        }
        At<unsigned>(destinationHolder, 8) = borrowedHolder;
        At<unsigned char>(destinationHolder, 4) = 1;
    } else {
        At<unsigned>(destinationHolder, 8) = 0;
        At<unsigned>(destinationHolder, 0xc) = 0;
        At<unsigned char>(destinationHolder, 4) = 0;
    }
}

void CopyTracks(FEScript* destination, FEScript* source,
                ScriptCopyPacket& incoming) {
    const unsigned char fieldwise = At<unsigned char>(&incoming, 4);
    const unsigned count = At<unsigned>(destination, 0x1c);
    if (fieldwise != 0) {
        incoming.fieldwiseOrIndex = 0;
        if (count == 0) {
            return;
        }
        unsigned offset = 0;
        do {
            BorrowTrack(destination, source, offset, incoming);
            const unsigned nextIndex = incoming.fieldwiseOrIndex + 1u;
            const unsigned freshCount = At<unsigned>(destination, 0x1c);
            offset += 0x38u;
            incoming.fieldwiseOrIndex = nextIndex;
            if (nextIndex >= freshCount) {
                break;
            }
        } while (true);
    } else {
        unsigned index = 0;
        unsigned offset = 0;
        unsigned limit = count;
        while (index < limit) {
            void* const from = Offset(At<void*>(source, 0x20), offset);
            void* const to = Offset(At<void*>(destination, 0x20), offset);
            FEKeyTrack::Assign(static_cast<FEKeyTrack*>(to),
                               static_cast<const FEKeyTrack*>(from));
            limit = At<unsigned>(destination, 0x1c);
            ++index;
            offset += 0x38u;
        }
    }
}

void CopyBody(void* payload) {
    auto& copy = *static_cast<ScriptCopy*>(payload);
    FEScript* const script = copy.credits.script;
    InitializePrefix(script);
    copy.credits.stage = 0;
    At<unsigned>(script, 0x24) = 0;
    At<unsigned>(script, 0x28) = 0;
    auto* const source = reinterpret_cast<FEScript*>(copy.incoming->sourceOrHolder);
    InitializeTail(script);
    const char* const name = At<const char*>(source, 0x2c);
    copy.credits.stage = 1;
    FEScript::SetName(script, name);
    At<unsigned>(script, 0x30) = At<unsigned>(source, 0x30);
    At<unsigned>(script, 0xc) = At<unsigned>(source, 0xc);
    At<unsigned>(script, 0x10) = At<unsigned>(source, 0x10);
    At<unsigned>(script, 0x14) = At<unsigned>(source, 0x14);
    FEScript::SetTrackCount(script, At<unsigned>(source, 0x1c));
    CopyTracks(script, source, *copy.incoming);
    CopyEvents(script, source);
    copy.credits.stage = -1;
}

void ReleaseCopy(void* payload) {
    ReleaseCredits(&static_cast<ScriptCopy*>(payload)->credits);
}
}  // namespace
}  // namespace script_lifetime

FEScript* FEScript::CopyConstructBorrowed(ScriptCopyPacket& incoming) {
    script_lifetime::ScriptCopy copy{{this}, &incoming};
    platform::RunWithRuntimeCleanup(script_lifetime::CopyBody,
                                    script_lifetime::ReleaseCopy, &copy);
    return this;
}

void NFS_THISCALL FEScript::Assign(FEScript* destination, FEScript* source) {
    using namespace script_lifetime;
    // Source is held before the first name callback. There is no self-copy
    // shortcut: native destroys/reopens its arrays even when they alias.
    asm volatile("" : "+r"(source) :: "memory");
    FEScript::SetName(destination, At<const char*>(source, 0x2c));
    At<unsigned>(destination, 0xc) = At<unsigned>(source, 0xc);
    At<unsigned>(destination, 0x10) = At<unsigned>(source, 0x10);
    At<unsigned>(destination, 0x14) = At<unsigned>(source, 0x14);
    FEScript::SetTrackCount(destination, At<unsigned>(source, 0x1c));
    unsigned index = 0;
    unsigned offset = 0;
    unsigned count = At<unsigned>(destination, 0x1c);
    while (index < count) {
        void* const from = Offset(At<void*>(source, 0x20), offset);
        void* const to = Offset(At<void*>(destination, 0x20), offset);
        FEKeyTrack::Assign(static_cast<FEKeyTrack*>(to),
                               static_cast<const FEKeyTrack*>(from));
        count = At<unsigned>(destination, 0x1c);
        ++index;
        offset += 0x38u;
    }
    CopyEvents(destination, source);
}
}  // namespace nfs::frontend
