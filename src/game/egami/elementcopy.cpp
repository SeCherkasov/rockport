#include "game/egami/image_descriptor.h"
#include "core/hook.h"
#include "game/string/formatting/formatter.h"
#include "core/original.h"
#include "game/egami/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::egami {
void NFS_THISCALL Export_7ea510(void* self, void* out);
}  // namespace nfs::egami



// The five copy bodies of the EAGL shape library, 0x007EB350..0x007EB74D --
// the ones the clone row in egami/clone.cpp runs on the element it has just
// allocated.
//
// All five are written to one pattern, and the pattern is what makes them
// readable. A descriptor of 0xC0 bytes is built on the stack by 0x007E9B30,
// the source element fills it through the reader its own type owns, the
// destination element is rebuilt from it through the matching writer, the flag
// bit 0x400 is cleared in the destination's first word, and the payload is
// copied across.
//
// The payload is addressed the way everything in this library is addressed: the
// word at +0x08 is a SELF-RELATIVE offset to the bytes and the word at +0x0C is
// their length, and a zero offset means the element has no payload at all --
// in which case the original copies from, or to, address zero rather than
// skipping. That is kept.
//
// What the five do not share is worth listing, because it is all that tells
// them apart:
//
//   0x007EB350 skips the payload copy when the word at +0x60 of the descriptor
//              came back non-zero, and it reads the destination's flag word
//              rather than masking it in place;
//   0x007EB500 clears the flag bit before it calls the writer, not after, and
//              carries two more words across at +0x10 and +0x14;
//   0x007EB5E0 formats "EAGL%d" into the destination payload afterwards, when
//              the source's length plus sixteen comes to more than 0x14. The
//              string is the one at 0x008C1918, next door to the "Created
//              Comment Element" label of the cloner that calls this body.
//
// Both remaining bodies are the pattern with nothing added.

namespace nfs::egami {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using ReadFn = void NFS_THISCALL(void* self, void* descriptor);
using WriteFn = void NFS_THISCALL(void* self, void* descriptor);

// `rep movs DWORD` and `rep movs BYTE` written as themselves. A loop, or
// __builtin_memcpy over a length that is not a constant, becomes a call to
// memcpy at -O3 and the original makes no call there.
inline void CopyBlock(void* destination, const void* source, unsigned bytes) {
    void* to = destination;
    const void* from = source;
    unsigned words = bytes >> 2;
    __asm__ volatile("rep movsl"
                     : "+D"(to), "+S"(from), "+c"(words)
                     :
                     : "memory");
    unsigned rest = bytes & 3u;
    __asm__ volatile("rep movsb"
                     : "+D"(to), "+S"(from), "+c"(rest)
                     :
                     : "memory");
}

// The payload of an element, or a null address when the element carries none.
inline unsigned char* Payload(void* element) {
    const unsigned step = At<unsigned>(element, 0x08);
    if (step == 0) return nullptr;
    return static_cast<unsigned char*>(element) + step;
}

// The whole of the shared shape: build the descriptor, read the source into it,
// write the destination out of it. The two calls differ per body, so they come
// in as addresses.
inline void Rebuild(void* self, void* other, ImageDescriptor& descriptor, unsigned reader,
                    unsigned writer) {
    descriptor.Reset();
    ::nfs::CodeAt<ReadFn>(reader)(self, &descriptor);
    ::nfs::CodeAt<WriteFn>(writer)(other, &descriptor);
}

inline void CopyPayload(void* self, void* other) {
    const unsigned bytes = At<unsigned>(self, 0x0c);
    CopyBlock(Payload(other), Payload(self), bytes);
}

}  // namespace

// 0x007EB350. thiscall, one stack argument, `ret 4`.
//
// The descriptor word at +0x60 vetoes the payload copy. The original reads the
// destination's flag word into a register before it looks at that word and
// writes the masked value back either way, which is what is written here.
void NFS_THISCALL CopyElement_7eb350(void* self, void* other) {
    ImageDescriptor descriptor;
    Rebuild(self, other, descriptor, CodeAddress(0x007ea470u),
            CodeAddress(0x007e9f70u));

    const unsigned flags = At<unsigned>(other, 0x00);
    const unsigned veto = At<unsigned>(&descriptor, 0x60);
    At<unsigned>(other, 0x00) = flags & 0xfffffbffu;
    if (veto != 0) return;

    CopyPayload(self, other);
}

// 0x007EB270. The same as 0x007EB350 over another pair of writers and with
// the veto word at +0x70 instead of +0x60.
void NFS_THISCALL CopyElement_7eb270(void* self, void* other) {
    ImageDescriptor descriptor;
    Rebuild(self, other, descriptor, CodeAddress(0x007ea3b0u),
            CodeAddress(0x007ea9a0u));

    const unsigned flags = At<unsigned>(other, 0x00);
    const unsigned veto = At<unsigned>(&descriptor, 0x70);
    At<unsigned>(other, 0x00) = flags & 0xfffffbffu;
    if (veto != 0) return;

    CopyPayload(self, other);
}

// 0x007EB430. thiscall, one stack argument, `ret 4`. The pattern with nothing
// added.
void NFS_THISCALL CopyElement_7eb430(void* self, void* other) {
    ImageDescriptor descriptor;
    Rebuild(self, other, descriptor, CodeAddress(0x007ea4c0u),
            CodeAddress(0x007ea050u));

    At<unsigned>(other, 0x00) &= 0xfffffbffu;
    CopyPayload(self, other);
}

// 0x007EB500. thiscall, one stack argument, `ret 4`.
//
// The flag bit goes out before the writer runs here, not after -- the writer
// this body uses does not touch that word, so the order is visible only in the
// disassembly. The two words at +0x10 and +0x14 are carried across by hand
// afterwards.
void NFS_THISCALL CopyElement_7eb500(void* self, void* other) {
    ImageDescriptor descriptor;
    descriptor.Reset();
    ::nfs::Named<ReadFn>(&::nfs::egami::Export_7ea510)(self, &descriptor);

    At<unsigned>(other, 0x00) &= 0xfffffbffu;
    ::nfs::CodeAt<WriteFn>(0x007ea130u)(other, &descriptor);

    At<unsigned>(other, 0x10) = At<unsigned>(self, 0x10);
    At<unsigned>(other, 0x14) = At<unsigned>(self, 0x14);

    CopyPayload(self, other);
}

// 0x007EB5E0. thiscall, one stack argument, `ret 4`.
//
// The pattern, and then a name written into the destination payload. The
// original computes the source's payload length plus sixteen and does the
// formatting only when that comes to more than 0x14 -- that is, when the
// payload is longer than four bytes -- and it hands the destination's own
// length, not the source's, to the formatter as the third argument.
void NFS_THISCALL CopyElement_7eb5e0(void* self, void* other) {
    ImageDescriptor descriptor;
    Rebuild(self, other, descriptor, CodeAddress(0x007ea560u),
            CodeAddress(0x007ea1f0u));

    At<unsigned>(other, 0x00) &= 0xfffffbffu;
    CopyPayload(self, other);

    if (static_cast<int>(At<unsigned>(self, 0x0c)) + 0x10 <= 0x14) return;
    ::nfs::str::format::PrintfFormatter::PrintBuffer(
        reinterpret_cast<char*>(Payload(other)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008C1918)), At<unsigned>(other, 0x0c));
}

// 0x007EB6E0. thiscall, one stack argument, `ret 4`. The pattern with nothing
// added.
void NFS_THISCALL CopyElement_7eb6e0(void* self, void* other) {
    ImageDescriptor descriptor;
    Rebuild(self, other, descriptor, CodeAddress(0x007ea5a0u),
            CodeAddress(0x007ea2b0u));

    At<unsigned>(other, 0x00) &= 0xfffffbffu;
    CopyPayload(self, other);
}

}  // namespace nfs::egami

NFS_BIND_CODE(0x007eb350, nfs::egami::CopyElement_7eb350);
NFS_DIAGNOSTIC_CODE(0x007eb350, nfs::egami::CopyElement_7eb350);
NFS_BIND_CODE(0x007eb270, nfs::egami::CopyElement_7eb270);
NFS_DIAGNOSTIC_CODE(0x007eb270, nfs::egami::CopyElement_7eb270);
NFS_BIND_CODE(0x007eb430, nfs::egami::CopyElement_7eb430);
NFS_DIAGNOSTIC_CODE(0x007eb430, nfs::egami::CopyElement_7eb430);
NFS_BIND_CODE(0x007eb500, nfs::egami::CopyElement_7eb500);
NFS_DIAGNOSTIC_CODE(0x007eb500, nfs::egami::CopyElement_7eb500);
NFS_BIND_CODE(0x007eb5e0, nfs::egami::CopyElement_7eb5e0);
NFS_DIAGNOSTIC_CODE(0x007eb5e0, nfs::egami::CopyElement_7eb5e0);
NFS_BIND_CODE(0x007eb6e0, nfs::egami::CopyElement_7eb6e0);
NFS_DIAGNOSTIC_CODE(0x007eb6e0, nfs::egami::CopyElement_7eb6e0);
