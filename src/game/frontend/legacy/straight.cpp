#include "game/car/suspension/drift_parameter_graph.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/frontend/race/pursuit_data.h"
#include "game/race/session/session_race_settings.h"
#include "game/math/vectors/vector_constants.h"
#include "game/net/sessions/session_peer_table.h"
#include "game/net/accounts/personarecord.h"
#include "game/frontend/map/marker_record_bank.h"
#include "core/original_data/location.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/field.h"
#include "game/frontend/legacy/marker_record.h"
#include "core/preserve.h"
#include "game/camera/controllers/cubiccameramover.h"
#include "game/frontend/original_data/objects.h"
#include "game/time/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// ClearBlock, ClearRun, ClearSixVectors and others, zEAXSound2.obj.

// Straight-line bodies: no branch, no call, no floating point.
//
// This is what the shape queue leaves behind. Each function here is unique --
// there is no second copy to share a template with -- but each is a flat run
// of stores read straight off the disassembler, so the reading is as
// mechanical as a shape and the risk sits somewhere else: in what a loop
// turns into.
//
// Every fill below is written out store by store on purpose. Spelled as a loop
// GCC hands the whole run to memset -- a call the original does not make, with
// edi and ecx clobbered on the way in. Unrolled, it emits what the original
// emits: one `movl $0x0` per field and nothing else touched. Same trap the
// string library already carries -fno-builtin for.
//
// Indices are dwords: w[0x1a] is the field at byte offset 0x68.

#include "game/lua/bindings/query_hit_marker.h"

namespace nfs::straight {
namespace {

template <typename T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

template <typename T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004E2230 -- clears ninety-five fields and leaves the rest of the object
// alone: two words at 0x40, one at 0x60, then the whole run from 0x68 to
// 0x1d4. The order the original stores them in is not the order they lie in,
// and it does not matter -- every store is the same zero.
void NFS_THISCALL NFSMixMap_ResetMapData(void* self) {
    unsigned* w = static_cast<unsigned*>(self);
    w[0x10] = w[0x11] = w[0x18] = w[0x1a] = w[0x1b] = w[0x1c] = w[0x1d] = 0;
    w[0x1e] = w[0x1f] = w[0x20] = w[0x21] = w[0x22] = w[0x23] = w[0x24] = 0;
    w[0x25] = w[0x26] = w[0x27] = w[0x28] = w[0x29] = w[0x2a] = w[0x2b] = 0;
    w[0x2c] = w[0x2d] = w[0x2e] = w[0x2f] = w[0x30] = w[0x31] = w[0x32] = 0;
    w[0x33] = w[0x34] = w[0x35] = w[0x36] = w[0x37] = w[0x38] = w[0x39] = 0;
    w[0x3a] = w[0x3b] = w[0x3c] = w[0x3d] = w[0x3e] = w[0x3f] = w[0x40] = 0;
    w[0x41] = w[0x42] = w[0x43] = w[0x44] = w[0x45] = w[0x46] = w[0x47] = 0;
    w[0x48] = w[0x49] = w[0x4a] = w[0x4b] = w[0x4c] = w[0x4d] = w[0x4e] = 0;
    w[0x4f] = w[0x50] = w[0x51] = w[0x52] = w[0x53] = w[0x54] = w[0x55] = 0;
    w[0x56] = w[0x57] = w[0x58] = w[0x59] = w[0x5a] = w[0x5b] = w[0x5c] = 0;
    w[0x5d] = w[0x5e] = w[0x5f] = w[0x60] = w[0x61] = w[0x62] = w[0x63] = 0;
    w[0x64] = w[0x65] = w[0x66] = w[0x67] = w[0x68] = w[0x69] = w[0x6a] = 0;
    w[0x6b] = w[0x6c] = w[0x6d] = w[0x6e] = w[0x6f] = w[0x70] = w[0x71] = 0;
    w[0x72] = w[0x73] = w[0x74] = w[0x75] = 0;
}

// 0x006C8B60 -- six four-word vectors, all zero. The original opens sixteen
// bytes of stack and rewrites the same temporary ahead of every store: that is
// an inlined vector constructor, not something the object ever sees.
void* NFS_THISCALL ClearSixVectors_6c8b60(void* self) {
    unsigned* w = static_cast<unsigned*>(self);
    w[0x0] = w[0x1] = w[0x2] = w[0x3] = w[0x4] = w[0x5] = w[0x6] = w[0x7] = 0;
    w[0x8] = w[0x9] = w[0xa] = w[0xb] = w[0xc] = w[0xd] = w[0xe] = w[0xf] = 0;
    w[0x10] = w[0x11] = w[0x12] = w[0x13] = w[0x14] = w[0x15] = w[0x16] = 0;
    w[0x17] = 0;
    return self;
}

// 0x0078E7D0 -- the head of the record, forty-four words from zero.
void NFS_THISCALL ZeroHeader_78e7d0(void* self) {
    auto* const block = static_cast<::nfs::net::PersonaBlock*>(self);
    block->field_00[0] = block->field_00[1] = block->field_00[2] = block->field_00[3] = block->field_00[4] = block->field_00[5] = block->field_00[6] = block->field_00[7] = 0;
    block->field_20[0].field_00[0] = block->field_20[0].field_00[1] = block->field_20[0].field_00[2] = block->field_20[0].field_00[3] = block->field_20[0].field_00[4] = block->field_20[0].field_14[0] = block->field_20[0].field_14[1] = block->field_20[0].field_14[2] = 0;
    block->field_20[0].field_14[3] = block->field_20[0].field_14[4] = block->field_20[0].field_14[5] = block->field_20[0].field_14[6] = block->field_20[1].field_00[0] = block->field_20[1].field_00[1] = block->field_20[1].field_00[2] = 0;
    block->field_20[1].field_00[3] = block->field_20[1].field_00[4] = block->field_20[1].field_14[0] = block->field_20[1].field_14[1] = block->field_20[1].field_14[2] = block->field_20[1].field_14[3] = block->field_20[1].field_14[4] = 0;
    block->field_20[1].field_14[5] = block->field_20[1].field_14[6] = block->field_20[2].field_00[0] = block->field_20[2].field_00[1] = block->field_20[2].field_00[2] = block->field_20[2].field_00[3] = block->field_20[2].field_00[4] = 0;
    block->field_20[2].field_14[0] = block->field_20[2].field_14[1] = block->field_20[2].field_14[2] = block->field_20[2].field_14[3] = block->field_20[2].field_14[4] = block->field_20[2].field_14[5] = block->field_20[2].field_14[6] = 0;
}

// 0x0056A540 -- a byte at the head, then the words. 0x24 is stepped over: the
// original leaves that one field as it found it.
void NFS_THISCALL ClearBlock_56a540(void* self) {
    unsigned* w = static_cast<unsigned*>(self);
    At<unsigned char>(self, 0x0) = 0;
    w[0x1] = w[0x2] = w[0x3] = w[0x4] = w[0x5] = w[0x6] = w[0x7] = w[0x8] = 0;
    w[0xa] = w[0xb] = w[0xc] = w[0xd] = w[0xe] = w[0xf] = w[0x10] = 0;
    w[0x11] = w[0x12] = w[0x13] = w[0x14] = w[0x15] = w[0x16] = w[0x17] = 0;
    w[0x18] = w[0x19] = w[0x1a] = w[0x1b] = w[0x1c] = w[0x1d] = w[0x1e] = 0;
    w[0x1f] = w[0x20] = w[0x21] = w[0x22] = w[0x23] = w[0x24] = w[0x25] = 0;
    w[0x26] = w[0x27] = w[0x28] = w[0x29] = w[0x2a] = 0;
}

// 0x0046D500 -- zeroes the object, then lays an identity matrix over 0x10.
// It answers `this` because its caller at 0x0048584D reads eax after the
// call: the original holds the object there from its first instruction.
// The identity is written after the fill, over fields the fill has already
// cleared, and the original does the same: the matrix constructor is inlined
// behind the member fill, not folded into it.
void* NFS_THISCALL ResetIdentity_46d500(void* self) {
    unsigned* w = static_cast<unsigned*>(self);
    w[0x0] = w[0x1] = w[0x2] = w[0x3] = w[0x4] = w[0x5] = w[0x6] = w[0x7] = 0;
    w[0x8] = w[0x9] = w[0xa] = w[0xb] = w[0xc] = w[0xd] = w[0xe] = w[0xf] = 0;
    w[0x10] = w[0x11] = w[0x12] = w[0x13] = w[0x14] = w[0x15] = w[0x16] = 0;
    w[0x17] = w[0x18] = w[0x19] = w[0x1a] = w[0x1b] = w[0x1c] = w[0x1d] = 0;
    w[0x1e] = 0;
    At<unsigned char>(self, 0x7c) = 0;
    w[0x20] = w[0x21] = 0;
    At<unsigned char>(self, 0x88) = 1;
    At<unsigned char>(self, 0x89) = 0;
    w[0x23] = 0;
    w[0x4] = 0x3f800000;
    w[0x5] = w[0x6] = w[0x7] = w[0x8] = 0;
    w[0x9] = 0x3f800000;
    w[0xa] = w[0xb] = w[0xc] = w[0xd] = 0;
    w[0xe] = 0x3f800000;
    w[0xf] = w[0x10] = w[0x11] = w[0x12] = 0;
    w[0x13] = 0x3f800000;
    return self;
}



// 0x006E7BB0 -- lays the same four-word constant into six slots, then the
// origin the caller passed with a one in the fourth lane, then the tint into
// four fields at once. 0xc7c35000 is -100000.0f.
//
// The original writes ecx nowhere, and its caller at 0x006EC5A0 leans on that:
// `call`, then `mov eax,ecx` against the object it just passed. GCC has no such
// knowledge and takes ecx as scratch, so the body sits behind a thunk that puts
// ecx back. Nothing reads eax after this one, so it answers nothing.
void NFS_THISCALL FillSixVectorsBody(void* self, const unsigned* origin,
                                     unsigned tint) {
    unsigned* w = static_cast<unsigned*>(self);
    const unsigned* pattern = ::nfs::math::vectorConstants.identityQuaternion;
    At<unsigned char>(self, 0x94) = 2;
    w[0x4] = pattern[0]; w[0x5] = pattern[1]; w[0x6] = pattern[2];
    w[0x7] = pattern[3];
    w[0x8] = pattern[0]; w[0x9] = pattern[1]; w[0xa] = pattern[2];
    w[0xb] = pattern[3];
    w[0xc] = pattern[0]; w[0xd] = pattern[1]; w[0xe] = pattern[2];
    w[0xf] = pattern[3];
    w[0x10] = pattern[0]; w[0x11] = pattern[1]; w[0x12] = pattern[2];
    w[0x13] = pattern[3];
    w[0x14] = pattern[0]; w[0x15] = pattern[1]; w[0x16] = pattern[2];
    w[0x17] = pattern[3];
    w[0x18] = pattern[0]; w[0x19] = pattern[1]; w[0x1a] = pattern[2];
    w[0x1b] = pattern[3];
    w[0x0] = origin[0];
    w[0x1] = origin[1];
    w[0x2] = origin[2];
    w[0x3] = 0x3f800000;
    w[0x28] = w[0x29] = w[0x2a] = w[0x2b] = tint;
    w[0x23] = 0;
    w[0x1f] = 0;
    w[0x24] = 0xc7c35000;
}

NFS_KEEP_ECX_THISCALL_R(2, void, FillSixVectors_6e7bb0,
                        (void*, const unsigned*, unsigned),
                        FillSixVectorsBody)

// 0x0046B0C0 -- three channels of a mixer are rewound at once: each takes the
// pair parked eight bytes above it and clears the word at 0x28. Four of the
// five members carry three channels, 0x84 carries one.
namespace {

inline void RewindChannel(void* channel) {
    At<unsigned>(channel, 0x0) = At<unsigned>(channel, 0x8);
    At<unsigned>(channel, 0x4) = At<unsigned>(channel, 0xc);
    At<unsigned short>(channel, 0x28) = 0;
}

inline void RewindThree(void* member) {
    RewindChannel(member);
    RewindChannel(static_cast<char*>(member) + 0x2c);
    RewindChannel(static_cast<char*>(member) + 0x58);
}

}  // namespace

void NFS_THISCALL CubicCameraMover_ResetState(void* self) {
    auto* const mover = static_cast<::nfs::camera::CubicCameraMover*>(self);
    RewindThree(mover->field_94);
    RewindChannel(mover->field_84);
    RewindThree(mover->field_88);
    RewindThree(mover->field_8c);
    RewindThree(mover->field_90);

    void* owner = At<void*>(self, 0x1c);
    At<unsigned char>(owner, 0x2a0) = 1;
    At<unsigned>(owner, 0x2ac) = Global<unsigned>(NFS_AT(realTimeTicks));

    unsigned* w = static_cast<unsigned*>(self);
    w[0x34] = w[0x35] = w[0x36] = w[0x37] = 0;
}

// 0x004FA970 -- twenty-eight words from the stack laid down from 0x4, with
// five fields cleared ahead of them. The `and esp,-16` at the head is the
// caller's alignment, not part of what the object gets.
void* NFS_THISCALL StoreTwentyEight_4fa970(void* self,
                                           unsigned v0, unsigned v1,
                                           unsigned v2, unsigned v3,
                                           unsigned v4, unsigned v5,
                                           unsigned v6, unsigned v7,
                                           unsigned v8, unsigned v9,
                                           unsigned v10, unsigned v11,
                                           unsigned v12, unsigned v13,
                                           unsigned v14, unsigned v15,
                                           unsigned v16, unsigned v17,
                                           unsigned v18, unsigned v19,
                                           unsigned v20, unsigned v21,
                                           unsigned v22, unsigned v23,
                                           unsigned v24, unsigned v25,
                                           unsigned v26, unsigned v27) {
    unsigned* w = static_cast<unsigned*>(self);
    w[0x0] = w[0x20] = w[0x21] = w[0x22] = w[0x24] = 0;
    w[0x1] = v0; w[0x2] = v1; w[0x3] = v2; w[0x4] = v3; w[0x5] = v4;
    w[0x6] = v5; w[0x7] = v6; w[0x8] = v7; w[0x9] = v8; w[0xa] = v9;
    w[0xb] = v10; w[0xc] = v11; w[0xd] = v12; w[0xe] = v13; w[0xf] = v14;
    w[0x10] = v15; w[0x11] = v16; w[0x12] = v17; w[0x13] = v18; w[0x14] = v19;
    w[0x15] = v20; w[0x16] = v21; w[0x17] = v22; w[0x18] = v23; w[0x19] = v24;
    w[0x1a] = v25; w[0x1b] = v26; w[0x1c] = v27;
    return self;
}

// 0x006254B0 -- a header of two, then twenty words from the stack.
void* NFS_THISCALL StoreTwenty_6254b0(void* self,
                                     unsigned v0, unsigned v1, unsigned v2,
                                     unsigned v3, unsigned v4, unsigned v5,
                                     unsigned v6, unsigned v7, unsigned v8,
                                     unsigned v9, unsigned v10, unsigned v11,
                                     unsigned v12, unsigned v13, unsigned v14,
                                     unsigned v15, unsigned v16, unsigned v17,
                                     unsigned v18, unsigned v19) {
    unsigned* w = static_cast<unsigned*>(self);
    w[0x1] = 0x60;
    w[0x0] = NFS_AT_INT(rdata_008A75B0, 0x10);
    w[0x2] = v0; w[0x3] = v1; w[0x4] = v2; w[0x5] = v3; w[0x6] = v4;
    w[0x7] = v5; w[0x8] = v6; w[0x9] = v7; w[0xa] = v8; w[0xb] = v9;
    w[0xc] = v10; w[0xd] = v11; w[0xe] = v12; w[0xf] = v13; w[0x10] = v14;
    w[0x11] = v15; w[0x12] = v16; w[0x13] = v17; w[0x14] = v18; w[0x15] = v19;
    return self;
}

// 0x0057EB40 -- primes the run of globals the head-up display reads. The entry
// it takes its two bytes from sits twenty-four bytes per record past 0x1c;
// 0x3f800000 is 1.0f.
void PrimeDisplayGlobals_57eb40() {
    auto& settings = ::nfs::race::SessionRaceSettings::Current();
    char* state = Global<char*>(NFS_AT(bss_0091CF90));
    const char* entry = state + 0x1c + 0x18 * At<unsigned>(state, 0x18);

    settings.unk_24 = 1;
    settings.unk_28 = 0;
    settings.unk_14 = 1;
    settings.unk_8 =
        *reinterpret_cast<const unsigned char*>(entry + 0xa);
    settings.unk_34 = 1;
    settings.unk_35 = 2;
    settings.unk_60 = 0;
    settings.unk_64 = 0x3f800000;
    settings.unk_68 = 0x3f800000;
    settings.unk_5c =
        *reinterpret_cast<const unsigned char*>(entry + 0x8);
    settings.unk_36 =
        At<unsigned char>(At<void*>(state, 0x10), 0x3a);
    settings.lapCount = 0;
    settings.trackCode = 0x7d0;
    settings.unk_4 = 0;
    settings.unk_18 = 0;
}

// 0x007A31D0 -- sets the flags a race starts with. The original re-reads the
// global before every field; the value it reads back is the same one each
// time. 0x141 takes the sixth bit of 0x12c inverted, and 0x190 takes three
// when 0x168 is one and one otherwise -- the original spells that second one
// as `sete` doubled and incremented.
void NFS_THISCALL PrimeRaceFlags_7a31d0(void* /*self*/) {
    char* state = Global<char*>(NFS_AT(bss_0091CF90));
    unsigned char sixth =
        static_cast<unsigned char>(At<unsigned>(state, 0x12c) >> 6);

    At<unsigned char>(state, 0x141) = static_cast<unsigned char>(~sixth & 1);
    At<unsigned char>(state, 0x191) = 0;
    At<unsigned char>(state, 0x190) =
        static_cast<unsigned char>(At<unsigned>(state, 0x168) == 1 ? 3 : 1);
    At<unsigned char>(state, 0x142) = 1;
    At<unsigned char>(state, 0x143) = 1;
    At<unsigned char>(state, 0x15f) = 1;
    At<unsigned>(state, 0x160) = 6;
    At<unsigned char>(state, 0x173) = 0;
    At<unsigned char>(state, 0x138) = 2;
}

// 0x00888C60 -- twenty-nine words of a table written one by one. The high half
// of each is a float and the low half is a one; the original writes them as
// whole words and so does this.
void PrimeTable_888c60() {
    NFS_OBJ(bss_009883C8) = 0x36c80001;
    NFS_OBJ(bss_009883CC) = 0x36dc0001;
    NFS_OBJ(bss_009883D0) = 0x36f00001;
    NFS_OBJ(bss_009883D4) = 0x37020001;
    NFS_OBJ(bss_009883D8) = 0x370c0001;
    NFS_OBJ(bss_009883DC) = 0x37160001;
    NFS_OBJ(bss_009883E0) = 0x37200001;
    NFS_OBJ(bss_009883E4) = 0x372a0001;
    NFS_OBJ(bss_009883E8) = 0x37340001;
    NFS_OBJ(bss_009883EC) = 0x373e0001;
    NFS_OBJ(bss_009883F0) = 0x37480001;
    NFS_OBJ(bss_009883F4) = 0x37520001;
    NFS_OBJ(bss_009883F8) = 0x375c0001;
    NFS_OBJ(bss_009883FC) = 0x37660001;
    NFS_OBJ(bss_00988400) = 0x37700001;
    NFS_OBJ(bss_00988404) = 0x377a0001;
    NFS_OBJ(bss_00988408) = 0x36480001;
    NFS_OBJ(bss_0098840C) = 0x36700001;
    NFS_OBJ(bss_00988410) = 0x368c0001;
    NFS_OBJ(bss_00988414) = 0x36a00001;
    NFS_OBJ(bss_00988418) = 0x36480001;
    NFS_OBJ(bss_0098841C) = 0x36200001;
    NFS_OBJ(bss_00988420) = 0x35f00001;
    NFS_OBJ(bss_00988424) = 0x35a00001;
    NFS_OBJ(bss_00988428) = 0x35200001;
    NFS_OBJ(bss_0098842C) = 0x35200001;
    NFS_OBJ(bss_00988430) = 0x35a00001;
    NFS_OBJ(bss_00988434) = 0x35f00001;
    NFS_OBJ(bss_00988438) = 0x36200001;
}

// 0x008865C0 -- clears thirty-two words of a table.
void ClearTable_8865c0() {
    auto& entries = ::nfs::frontend::CurrentPursuitData().milestones;
    for (unsigned i = 0; i < 32; i += 2) {
        entries[i] = entries[i + 1] = nullptr;
    }
}

// 0x00888540 -- fourteen words of angles, in radians and their sines.
void PrimeAngles_888540() {
    volatile auto& points = ::nfs::car::DriftDampingCurvePoints();
    points[0].place = __builtin_bit_cast(float, 0x0u);
    points[0].value = __builtin_bit_cast(float, 0x0u);
    points[1].place = __builtin_bit_cast(float, 0x3e860a92u);
    points[1].value = __builtin_bit_cast(float, 0x3dcccccdu);
    points[2].place = __builtin_bit_cast(float, 0x3f060a92u);
    points[2].value = __builtin_bit_cast(float, 0x3ee66666u);
    points[3].place = __builtin_bit_cast(float, 0x3f490fdbu);
    points[3].value = __builtin_bit_cast(float, 0x3f59999au);
    points[4].place = __builtin_bit_cast(float, 0x3f860a92u);
    points[4].value = __builtin_bit_cast(float, 0x3f733333u);
    points[5].place = __builtin_bit_cast(float, 0x3fc6d3f2u);
    points[5].value = __builtin_bit_cast(float, 0x3f933333u);
    points[6].place = __builtin_bit_cast(float, 0x3fc90fdbu);
    points[6].value = __builtin_bit_cast(float, 0x0u);
}

// 0x0078EE80 and 0x0078EF00 -- three slots of the same shape, twenty-eight
// bytes apart, put back to their empty state; 0xbf800000 is -1.0f. The second
// one clears a count behind them as well, and is otherwise the same code.
namespace {

template <unsigned Index>
inline void ResetSlot() {
    static_assert(Index < ::nfs::net::kSessionPeerCount);
    const unsigned address = ::nfs::net::SessionPeerTableAddress() + Index * ::nfs::net::kSessionPeerStride;
    Global<unsigned>(address + 0x4) = 0xffffffff;
    Global<unsigned>(address + 0x0) = 0xffffffff;
    Global<unsigned short>(address + 0x8) = 0;
    Global<unsigned>(address + 0x10) = 0;
    Global<unsigned>(address + 0x14) = 0;
    Global<unsigned>(address + 0x18) = 0xbf800000;
}

}  // namespace

void ResetSlots_78ee80() {
    ResetSlot<0>();
    ResetSlot<1>();
    ResetSlot<2>();
}

void ResetSlotsAndCount_78ef00() {
    ResetSlot<0>();
    ResetSlot<1>();
    ResetSlot<2>();
    NFS_OBJ(networkSessionEntryCount) = 0;
}

// 0x006216A0 -- fourteen words from the stack, then the header over them.
void* NFS_THISCALL StoreFourteen_6216a0(void* self,
                                        unsigned v0, unsigned v1, unsigned v2,
                                        unsigned v3, unsigned v4, unsigned v5,
                                        unsigned v6, unsigned v7, unsigned v8,
                                        unsigned v9, unsigned v10,
                                        unsigned v11, unsigned v12,
                                        unsigned v13) {
    unsigned* w = static_cast<unsigned*>(self);
    w[0x2] = v0; w[0x3] = v1; w[0x4] = v2; w[0x5] = v3; w[0x6] = v4;
    w[0x7] = v5; w[0x8] = v6; w[0x9] = v7; w[0xa] = v8; w[0xb] = v9;
    w[0xc] = v10; w[0xd] = v11; w[0xe] = v12;
    w[0x1] = 0x40;
    w[0x0] = ::nfs::lua::QueryHitMarker::DispatchAddress();
    w[0xf] = v13;
    return self;
}

// 0x004F6A90 -- constructor of the same family as 0x004F5CE0: same head, same
// pair of globals, its own table behind it.
void* NFS_THISCALL Construct_4f6a90(void* self) {
    unsigned* w = static_cast<unsigned*>(self);
    At<unsigned short>(self, 0x1c) = 0;
    w[0x6] = w[0x5] = w[0x3] = w[0x4] = w[0x1] = 0;
    At<unsigned char>(self, 0x8) = 0;
    Global<unsigned>(NFS_AT(bss_009142D8)) = Global<unsigned>(NFS_AT(bss_009142DC)) = 0;
    w[0x9] = 0;
    w[0x0] = NFS_AT_INT(rdata_00899664, 0x2bc);
    NFS_OBJ(bss_00914260) = NFS_OBJ(bss_00914264) = 0;
    NFS_OBJ(bss_00914268) = NFS_OBJ(bss_0091426C) = 0;
    NFS_OBJ(bss_00914270) = NFS_OBJ(bss_00914274) = 0;
    NFS_OBJ(bss_00914278) = NFS_OBJ(bss_0091427C) = 0;
    NFS_OBJ(bss_00914280) = NFS_OBJ(bss_00914284) = 0;
    NFS_OBJ(bss_00914288) = NFS_OBJ(bss_0091428C) = 0;
    return self;
}

// 0x004F6210 -- the third of the family, and the only one that leaves numbers
// behind: seven, sixteen and thirteen at 0x44, 0x4c and 0x50.
void* NFS_THISCALL Construct_4f6210(void* self) {
    unsigned* w = static_cast<unsigned*>(self);
    At<unsigned short>(self, 0x1c) = 0;
    w[0x6] = w[0x5] = w[0x3] = w[0x4] = w[0x1] = 0;
    At<unsigned char>(self, 0x8) = 0;
    Global<unsigned>(NFS_AT(bss_009142D8)) = Global<unsigned>(NFS_AT(bss_009142DC)) = 0;
    w[0x9] = 0;
    w[0x0] = NFS_AT_INT(rdata_00899664, 0xa0);
    w[0x18] = w[0x19] = w[0x1a] = w[0x1c] = w[0x1d] = w[0x1e] = 0;
    w[0x20] = w[0x21] = w[0x22] = 0;
    At<unsigned char>(self, 0x54) = 0;
    w[0x11] = 0x7;
    w[0x12] = 0;
    w[0x13] = 0x10;
    w[0x14] = 0xd;
    w[0xc] = w[0xe] = w[0xb] = 0;
    return self;
}

// 0x0066F740 -- swaps twenty-four bytes between two records. The original
// reads all six words of the first into registers and stack before it writes
// a single word of it, so the two may be the same record; the locals here keep
// that true.
void SwapSixWords_66f740(void* first, void* second) {
    unsigned* left = static_cast<unsigned*>(first);
    unsigned* right = static_cast<unsigned*>(second);
    unsigned a = left[0], b = left[1], c = left[2];
    unsigned d = left[3], e = left[4], f = left[5];

    left[0] = right[0]; left[1] = right[1]; left[2] = right[2];
    left[3] = right[3]; left[4] = right[4]; left[5] = right[5];

    right[0] = a; right[1] = b; right[2] = c;
    right[3] = d; right[4] = e; right[5] = f;
}

// 0x00576BD0 -- nineteen words from 0x2f4.
void NFS_THISCALL ClearRun_576bd0(void* self) {
    // 576BD2..576C3E clears six complete records, then the count, in order.
    for (unsigned index = 0; index < 6u; ++index) {
        auto* const record = ::nfs::frontend::FEMarkerSecondaryAt(self, index);
        ::nfs::StoreWord<unsigned>(record, offsetof(::nfs::frontend::FEMarkerRecord, key_0), 0u);
        __asm__ __volatile__("" : : : "memory");
        ::nfs::StoreWord<unsigned>(record, offsetof(::nfs::frontend::FEMarkerRecord, key_1), 0u);
        __asm__ __volatile__("" : : : "memory");
        ::nfs::StoreWord<unsigned>(record, offsetof(::nfs::frontend::FEMarkerRecord, active), 0u);
        __asm__ __volatile__("" : : : "memory");
    }
    auto* const obj = static_cast<::nfs::frontend::MarkerRecordBankStorage*>(self);
    ::nfs::StoreWord<unsigned>(&obj->secondaryCount, 0, 0u);
}

// 0x006BC920 -- sixteen words from the stack, straight onto the head.
void* NFS_THISCALL StoreSixteen_6bc920(void* self,
                                       unsigned v0, unsigned v1, unsigned v2,
                                       unsigned v3, unsigned v4, unsigned v5,
                                       unsigned v6, unsigned v7, unsigned v8,
                                       unsigned v9, unsigned v10, unsigned v11,
                                       unsigned v12, unsigned v13,
                                       unsigned v14, unsigned v15) {
    unsigned* w = static_cast<unsigned*>(self);
    w[0x0] = v0; w[0x1] = v1; w[0x2] = v2; w[0x3] = v3; w[0x4] = v4;
    w[0x5] = v5; w[0x6] = v6; w[0x7] = v7; w[0x8] = v8; w[0x9] = v9;
    w[0xa] = v10; w[0xb] = v11; w[0xc] = v12; w[0xd] = v13; w[0xe] = v14;
    w[0xf] = v15;
    return self;
}

// 0x007EA3B0 -- unpacks the flag word at the head of the object into one word
// each. The original re-reads the word before every bit it takes; the value is
// the same every time, so it is read once here.
void NFS_THISCALL UnpackFlags_7ea3b0(void* self, void* out) {
    const unsigned bits = At<unsigned>(self, 0x0);
    unsigned* w = static_cast<unsigned*>(out);

    w[0x2] = (bits >> 0xa) & 1;
    w[0x3] = (bits >> 0xb) & 1;
    w[0x4] = (bits >> 0x9) & 1;
    w[0x1] |= 2;
    w[0x5] = bits & 0xff;
    w[0x8] = At<unsigned>(self, 0x10);
    w[0x9] = At<unsigned>(self, 0x14);
    w[0x6] = At<unsigned>(self, 0x18);
    w[0x7] = At<unsigned>(self, 0x1c);
    w[0xa] = bits >> 0x1c;
    w[0xb] = (bits >> 0x16) & 1;
    w[0xd] = At<unsigned char>(self, 0x2) & 1;
    w[0xe] = (bits >> 0x11) & 1;
    w[0xf] = (bits >> 0x12) & 1;
    w[0x10] = (bits >> 0x13) & 1;
    w[0x11] = (bits >> 0x14) & 1;
    w[0x12] = (bits >> 0x15) & 1;
    w[0x13] = (bits >> 0x17) & 1;
    w[0xc] = At<unsigned char>(self, 0x3) & 1;
}

}  // namespace nfs::straight

NFS_BIND_CODE(0x004E2230, nfs::straight::NFSMixMap_ResetMapData);
NFS_DIAGNOSTIC_CODE(0x004E2230, nfs::straight::NFSMixMap_ResetMapData);
NFS_BIND_CODE(0x0046B0C0, nfs::straight::CubicCameraMover_ResetState);
NFS_DIAGNOSTIC_CODE(0x0046B0C0, nfs::straight::CubicCameraMover_ResetState);
NFS_BIND_CODE(0x0046D500, nfs::straight::ResetIdentity_46d500);
NFS_DIAGNOSTIC_CODE(0x0046D500, nfs::straight::ResetIdentity_46d500);
NFS_BIND_CODE(0x004FA970, nfs::straight::StoreTwentyEight_4fa970);
NFS_DIAGNOSTIC_CODE(0x004FA970, nfs::straight::StoreTwentyEight_4fa970);
NFS_BIND_CODE(0x0056A540, nfs::straight::ClearBlock_56a540);
NFS_DIAGNOSTIC_CODE(0x0056A540, nfs::straight::ClearBlock_56a540);
NFS_BIND_CODE(0x0057EB40, nfs::straight::PrimeDisplayGlobals_57eb40);
NFS_DIAGNOSTIC_CODE(0x0057EB40, nfs::straight::PrimeDisplayGlobals_57eb40);
NFS_BIND_CODE(0x006254B0, nfs::straight::StoreTwenty_6254b0);
NFS_DIAGNOSTIC_CODE(0x006254B0, nfs::straight::StoreTwenty_6254b0);
NFS_BIND_CODE(0x006C8B60, nfs::straight::ClearSixVectors_6c8b60);
NFS_DIAGNOSTIC_CODE(0x006C8B60, nfs::straight::ClearSixVectors_6c8b60);
NFS_BIND_CODE(0x006E7BB0, nfs::straight::FillSixVectors_6e7bb0);
NFS_DIAGNOSTIC_CODE(0x006E7BB0, nfs::straight::FillSixVectors_6e7bb0);
NFS_BIND_CODE(0x0078E7D0, nfs::straight::ZeroHeader_78e7d0);
NFS_DIAGNOSTIC_CODE(0x0078E7D0, nfs::straight::ZeroHeader_78e7d0);
NFS_BIND_CODE(0x007A31D0, nfs::straight::PrimeRaceFlags_7a31d0);
NFS_DIAGNOSTIC_CODE(0x007A31D0, nfs::straight::PrimeRaceFlags_7a31d0);
NFS_BIND_CODE(0x004F6210, nfs::straight::Construct_4f6210);
NFS_DIAGNOSTIC_CODE(0x004F6210, nfs::straight::Construct_4f6210);
NFS_BIND_CODE(0x004F6A90, nfs::straight::Construct_4f6a90);
NFS_DIAGNOSTIC_CODE(0x004F6A90, nfs::straight::Construct_4f6a90);
NFS_BIND_CODE(0x00576BD0, nfs::straight::ClearRun_576bd0);
NFS_DIAGNOSTIC_CODE(0x00576BD0, nfs::straight::ClearRun_576bd0);
NFS_BIND_CODE(0x006216A0, nfs::straight::StoreFourteen_6216a0);
NFS_DIAGNOSTIC_CODE(0x006216A0, nfs::straight::StoreFourteen_6216a0);
NFS_BIND_CODE(0x0066F740, nfs::straight::SwapSixWords_66f740);
NFS_DIAGNOSTIC_CODE(0x0066F740, nfs::straight::SwapSixWords_66f740);
NFS_BIND_CODE(0x006BC920, nfs::straight::StoreSixteen_6bc920);
NFS_DIAGNOSTIC_CODE(0x006BC920, nfs::straight::StoreSixteen_6bc920);
NFS_BIND_CODE(0x0078EE80, nfs::straight::ResetSlots_78ee80);
NFS_DIAGNOSTIC_CODE(0x0078EE80, nfs::straight::ResetSlots_78ee80);
NFS_BIND_CODE(0x0078EF00, nfs::straight::ResetSlotsAndCount_78ef00);
NFS_DIAGNOSTIC_CODE(0x0078EF00, nfs::straight::ResetSlotsAndCount_78ef00);
NFS_BIND_CODE(0x007EA3B0, nfs::straight::UnpackFlags_7ea3b0);
NFS_DIAGNOSTIC_CODE(0x007EA3B0, nfs::straight::UnpackFlags_7ea3b0);
NFS_BIND_CODE(0x008865C0, nfs::straight::ClearTable_8865c0);
NFS_DIAGNOSTIC_CODE(0x008865C0, nfs::straight::ClearTable_8865c0);
NFS_BIND_CODE(0x00888540, nfs::straight::PrimeAngles_888540);
NFS_DIAGNOSTIC_CODE(0x00888540, nfs::straight::PrimeAngles_888540);
NFS_BIND_CODE(0x00888C60, nfs::straight::PrimeTable_888c60);
NFS_DIAGNOSTIC_CODE(0x00888C60, nfs::straight::PrimeTable_888c60);
