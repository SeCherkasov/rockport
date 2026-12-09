#include "game/audio/banks/message_bank_node_lists.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int ReleaseRegistryMutex();
int WaitRegistryMutex();
}  // namespace nfs::audio



// More leaves of the sound bank library of audio/csisrecords.cpp and
// audio/csisbanks.cpp: the fallback owner at 0x009C29D4, a call made
// under the registry mutex, and one-step accessors past a record header.
// None has a caller in the image.

namespace nfs::audio {
namespace {

template <class T>
T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<T*>(
        const_cast<unsigned char*>(static_cast<const unsigned char*>(base)) +
        offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// Slot 1 of the owner at 0x009C29D4: gives a block back, thiscall, two
// words (the block and a nought), as audio/refrelease.cpp calls it.
using GiveBack830edbFn = void NFS_THISCALL(void* owner, void* block, int kind);

// 0x00830EDB, 16 bytes. Hands the object in ecx to the owner held at
// 0x009C29D4 through its slot 1 with a nought, without a test on the
// owner -- the fallback arm of 0x00830EAB. Thiscall, no stack words, bare
// `ret`.
void NFS_THISCALL GiveBack_830edb(void* self) {
    void* const owner = NFS_OBJ(bss_009C29D4);
    (*static_cast<GiveBack830edbFn***>(owner))[1](owner, self, 0);
}

// 0x00830F71, 27 bytes. Stores the owner word of 0x009C29D4 through the
// argument and answers nought when it is set, -6 when it is not (`neg;
// sbb; and 6; add -6`, read again from the global). cdecl, one word, bare
// `ret`.
int Owner_830f71(void** out) {
    *out = NFS_OBJ(bss_009C29D4);
    return NFS_OBJ(bss_009C29D4) != nullptr ? 0 : -6;
}

// 0x00831029 / 0x0083103A -- wait for and release the registry mutex,
// cdecl, no words (audio/registrar.cpp). 0x008318C7 -- cdecl, two words,
// answers a status.
using Wait831b0fFn = int();
using Release831b0fFn = int();

// 0x00831B0F, 32 bytes. 0x008318C7 on both arguments between taking and
// releasing the registry mutex; its answer is the answer. cdecl, two
// words, bare `ret`.
int CallLocked_831b0f(void* first, void* second) {
    ::nfs::Named<Wait831b0fFn>(&::nfs::audio::WaitRegistryMutex)();
    const int answer =
        ::nfs::audio::MessageBankNodeLists::AddWatcher(first, second);
    ::nfs::Named<Release831b0fFn>(&::nfs::audio::ReleaseRegistryMutex)();
    return answer;
}

// 0x00831B4F, 12 bytes. Twice the count plus 7, rounded down to a
// multiple of four (`lea eax,[eax+eax*1+0x7]; and eax,-4`). cdecl, one
// word, bare `ret`.
unsigned PaddedSize_831b4f(unsigned count) {
    return (count + count + 7u) & ~3u;
}

// 0x00831B63, 12 bytes. The high nibble of the byte at +0x8, as a whole
// word. cdecl, one word, bare `ret`.
unsigned HighNibble_831b63(const void* record) {
    return static_cast<unsigned>(At<unsigned char>(record, 0x8)) >> 4;
}

// 0x00831B7B, 13 bytes. Bit 2 of the byte at +0xA, in al only (the rest
// of eax is the record's address). cdecl, one word, bare `ret`.
unsigned char Bit2_831b7b(const void* record) {
    return static_cast<unsigned char>(At<unsigned char>(record, 0xa) >> 2) &
           1u;
}

// 0x00831B95, 13 bytes. Bit 4 of the byte at +0xA, in al only. cdecl, one
// word, bare `ret`.
unsigned char Bit4_831b95(const void* record) {
    return static_cast<unsigned char>(At<unsigned char>(record, 0xa) >> 4) &
           1u;
}

// 0x00831BAF, 20 bytes. The address past a header of 0x18 bytes and a run
// of half-words counted by the half-word at +0x10, rounded up to four
// bytes. cdecl, one word, bare `ret`.
const unsigned char* PastWords_831baf(const unsigned char* record) {
    const unsigned run =
        (static_cast<unsigned>(At<unsigned short>(record, 0x10)) * 2u + 3u) &
        ~3u;
    return record + run + 0x18;
}

// 0x00831BD7, 20 bytes. The same past a header of 0xC bytes, the count in
// the byte at +0x6. cdecl, one word, bare `ret`.
const unsigned char* PastWords_831bd7(const unsigned char* record) {
    const unsigned run =
        (static_cast<unsigned>(At<unsigned char>(record, 0x6)) * 2u + 3u) &
        ~3u;
    return record + run + 0xc;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00830edb, nfs::audio::GiveBack_830edb);
NFS_DIAGNOSTIC_CODE(0x00830edb, nfs::audio::GiveBack_830edb);
NFS_BIND_CODE(0x00830f71, nfs::audio::Owner_830f71);
NFS_DIAGNOSTIC_CODE(0x00830f71, nfs::audio::Owner_830f71);
NFS_BIND_CODE(0x00831b0f, nfs::audio::CallLocked_831b0f);
NFS_DIAGNOSTIC_CODE(0x00831b0f, nfs::audio::CallLocked_831b0f);
NFS_BIND_CODE(0x00831b4f, nfs::audio::PaddedSize_831b4f);
NFS_DIAGNOSTIC_CODE(0x00831b4f, nfs::audio::PaddedSize_831b4f);
NFS_BIND_CODE(0x00831b63, nfs::audio::HighNibble_831b63);
NFS_DIAGNOSTIC_CODE(0x00831b63, nfs::audio::HighNibble_831b63);
NFS_BIND_CODE(0x00831b7b, nfs::audio::Bit2_831b7b);
NFS_DIAGNOSTIC_CODE(0x00831b7b, nfs::audio::Bit2_831b7b);
NFS_BIND_CODE(0x00831b95, nfs::audio::Bit4_831b95);
NFS_DIAGNOSTIC_CODE(0x00831b95, nfs::audio::Bit4_831b95);
NFS_BIND_CODE(0x00831baf, nfs::audio::PastWords_831baf);
NFS_DIAGNOSTIC_CODE(0x00831baf, nfs::audio::PastWords_831baf);
NFS_BIND_CODE(0x00831bd7, nfs::audio::PastWords_831bd7);
NFS_DIAGNOSTIC_CODE(0x00831bd7, nfs::audio::PastWords_831bd7);
