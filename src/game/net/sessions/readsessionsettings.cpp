#include "game/net/legacy/bitstreamrecord.h"
#include "game/frontend/online/onlineracer.h"
#include "game/attrib/instances/attrib.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
float NFS_THISCALL ReadFloat_78f9b0(void* self);;
using ReadFloat_78f9b0Fn = float NFS_THISCALL(void* self);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world


namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00761950. Thiscall (self, index, value, stream), `ret 0xC`. Reads the
// session settings off the bit stream (0x0078A3A0, each read into a word
// cleared first) into the block at +0x134 of the profile at 0x0091CF90:
// 8 bits to the word +0x34, three single bits to the bytes +0x0F, +0x2B
// and +0x0E (set when the bit is 1), 8, 16 and 8 bits to the bytes +0x5D,
// +0x5C and +0x5E, and the float 0x0078F9B0 answers to +0x60. After
// 0x00735B60 slot 0 (+0x08) moves into slot `index` when that is not 0,
// +0x04 takes the slot and its byte +0x1148 the index; 0x00761700 gets (value,
// 0, 1, 0), and a last 8 bits are read and dropped.
using SettingsFloatFn = float NFS_THISCALL(void* stream);
using SettingsPlainFn = void NFS_THISCALL(void* self);
using SettingsStartFn = void NFS_THISCALL(void* self, unsigned value, int a,
                                          int b, int c);

void NFS_THISCALL ReadSessionSettings_761950(void* self, unsigned index,
                                             unsigned value, void* stream) {
    unsigned char* const block =
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134;
    unsigned word = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &word, 8);
    At<unsigned>(block, 0x34) = static_cast<unsigned char>(word);
    unsigned bits = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &bits, 1);
    At<unsigned char>(block, 0xf) = bits == 1 ? 1 : 0;
    bits = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &bits, 1);
    At<unsigned char>(block, 0x2b) = bits == 1 ? 1 : 0;
    bits = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &bits, 1);
    At<unsigned char>(block, 0xe) = bits == 1 ? 1 : 0;
    bits = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &bits, 8);
    At<unsigned char>(block, 0x5d) = static_cast<unsigned char>(bits);
    bits = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &bits, 0x10);
    At<unsigned char>(block, 0x5c) = static_cast<unsigned char>(bits);
    bits = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &bits, 8);
    At<unsigned char>(block, 0x5e) = static_cast<unsigned char>(bits);
    At<float>(block, 0x60) = static_cast<float>(
        ::nfs::Named<::nfs::net::ReadFloat_78f9b0Fn>(&::nfs::net::ReadFloat_78f9b0)(stream));
    ::nfs::CodeAt<SettingsPlainFn>(0x00735b60u)(self);
    unsigned char* const at = static_cast<unsigned char*>(self);
    if (index != 0) {
        ::nfs::StoreWord<unsigned>(at, 0x8 + index * 4, At<unsigned>(at, 0x8));
        At<unsigned>(at, 0x8) = 0;
    }
    void* const chosen = At<void*>(at, 0x8 + index * 4);
    At<void*>(at, 0x4) = chosen;
    static_cast<::nfs::frontend::OnlineRacer*>(chosen)->field_1148 = static_cast<unsigned char>(index);
    ::nfs::CodeAt<SettingsStartFn>(0x00761700u)(self, value, 0, 1, 0);
    bits = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &bits, 8);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00761950, nfs::net::ReadSessionSettings_761950);
NFS_DIAGNOSTIC_CODE(0x00761950, nfs::net::ReadSessionSettings_761950);
