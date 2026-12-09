#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::camera {

// The three sixteen-byte payloads are raw transport, including float bits.
struct __attribute__((may_alias)) CameraMomentQuad {
    volatile unsigned words[4];
};
struct __attribute__((may_alias)) CameraMomentArguments {
    CameraMomentQuad blocks[3];
    volatile unsigned word40;
    volatile unsigned word44;
};
static_assert(sizeof(CameraMomentArguments) == 0x38);

struct __attribute__((may_alias)) GamePlayMomentMessage {
    volatile unsigned kind;
    volatile unsigned subject;
    volatile unsigned byteSize;
    volatile unsigned unk0c;
    CameraMomentArguments payload;

    // actualPayload is the original fourteen-word incoming packet. GetKind
    // may call out before any of those words are read.
    void Initialize(const volatile CameraMomentArguments& actualPayload);

    GamePlayMomentMessage* ConstructFromQuads(const unsigned (&first)[4],
                                             const unsigned (&second)[4],
                                             const unsigned (&third)[4],
                                             unsigned word40, unsigned word44);
};
static_assert(sizeof(GamePlayMomentMessage) == 0x48);
static_assert(offsetof(GamePlayMomentMessage, subject) == 0x4);
static_assert(offsetof(GamePlayMomentMessage, payload) == 0x10);
static_assert(offsetof(CameraMomentArguments, word40) == 0x30);
static_assert(offsetof(CameraMomentArguments, word44) == 0x34);

// Keep the proven thiscall fourteen-word ABI for existing camera callers.
__attribute__((noipa))
void* NFS_THISCALL ConstructGamePlayMoment(void*,
    unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned,
    unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned);

inline GamePlayMomentMessage* GamePlayMomentMessage::ConstructFromQuads(
    const unsigned (&first)[4], const unsigned (&second)[4],
    const unsigned (&third)[4], unsigned word40, unsigned word44) {
    // The caller has already sampled these words. Send them through the
    // physical entry so it still borrows its actual incoming stack packet.
    return static_cast<GamePlayMomentMessage*>(ConstructGamePlayMoment(this,
        first[0], first[1], first[2], first[3],
        second[0], second[1], second[2], second[3],
        third[0], third[1], third[2], third[3], word40, word44));
}

} // namespace nfs::camera
