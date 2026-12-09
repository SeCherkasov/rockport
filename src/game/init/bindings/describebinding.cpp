#include "platform/input.h"
#include "game/input/devices/device_runtime_slots.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
}  // namespace nfs::str



// DescribeBinding, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00460CA0 bStrNCpy -- cdecl, three arguments, `ret`.
using StrNCpyFn = char* (char* dest, const char* source, int size);
// USER32 MapVirtualKeyA and ToUnicode.
using MapVirtualKeyFn = unsigned NFS_STDCALL(unsigned code, unsigned kind);
using ToUnicodeFn = int NFS_STDCALL(unsigned key, unsigned scan,
                                    const unsigned char* state, wchar_t* out,
                                    int room);
// 0x0057E8A0 -- cdecl, three arguments, `ret`.
using NarrowFn = void(char* dest, int size, const wchar_t* source);
// 0x00627CE0 -- cdecl, one argument, `ret`. What it answers is a hash, not a
// string: 0x0056BC30 below hands it straight to HashTable_FindByHash.
using NameOfFn = unsigned(void* record);
// 0x0056BC30 -- cdecl, three arguments; it ends on a tail jump into bStrNCpy
// rather than a `ret`, having looked the third argument up as a hash and put
// the string it found in the source slot.
using AppendFn = char* (char* dest, int size, unsigned key);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00627FF0 -- write the name of one binding into the caller's buffer.
//
// cdecl, four arguments, `ret`.
//
// The buffer is cleared to the empty string first -- 0x00890978 holds a lone
// zero byte -- so every way out below leaves it valid.
//
// When the third argument is 1 the binding is a keyboard key, and its name is
// the character the key would type. The original asks Windows for it: the
// key's code at +0x04 of the record is mapped with MapVirtualKeyA(code, 3),
// the key state array comes from slot 1 of the object at 0x0091F1D8, and
// ToUnicode turns the pair into wide characters in a scratch buffer of 0x104
// of them. A non-zero count is narrowed into the caller's buffer by
// 0x0057E8A0.
//
// The first MapVirtualKeyA call is made and its answer dropped on the floor;
// the second, with the same two arguments, is the one whose answer reaches
// ToUnicode. It is kept because the original makes it and a call into USER32
// is not ours to decide is idle.
//
// The four characters that send a typed name back to the fallback are space,
// backspace, tab and carriage return: they have no printable name, so the
// binding is named by the hash 0x00627CE0 answers and written by 0x0056BC30,
// which looks that hash up in the string table and copies what it finds. That
// fallback is also the whole of the function for every other kind of binding,
// which is why the third argument being anything but 1 walks straight into it.
//
// The scratch buffer is cleared word by word rather than in a loop, because a
// loop at -O3 would become a call to memset and the original makes
// no call there.
// ---------------------------------------------------------------------------
void DescribeBinding_627ff0(char* text, int size, int kind, void* record) {
    ::nfs::CodeAt<StrNCpyFn>(0x00460ca0u)(
        text, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), size);

    int typed = 0;
    if (kind == 1) {
        unsigned scratch[0x82];
        scratch[0x00] = 0;
        scratch[0x01] = 0;
        scratch[0x02] = 0;
        scratch[0x03] = 0;
        scratch[0x04] = 0;
        scratch[0x05] = 0;
        scratch[0x06] = 0;
        scratch[0x07] = 0;
        scratch[0x08] = 0;
        scratch[0x09] = 0;
        scratch[0x0a] = 0;
        scratch[0x0b] = 0;
        scratch[0x0c] = 0;
        scratch[0x0d] = 0;
        scratch[0x0e] = 0;
        scratch[0x0f] = 0;
        scratch[0x10] = 0;
        scratch[0x11] = 0;
        scratch[0x12] = 0;
        scratch[0x13] = 0;
        scratch[0x14] = 0;
        scratch[0x15] = 0;
        scratch[0x16] = 0;
        scratch[0x17] = 0;
        scratch[0x18] = 0;
        scratch[0x19] = 0;
        scratch[0x1a] = 0;
        scratch[0x1b] = 0;
        scratch[0x1c] = 0;
        scratch[0x1d] = 0;
        scratch[0x1e] = 0;
        scratch[0x1f] = 0;
        scratch[0x20] = 0;
        scratch[0x21] = 0;
        scratch[0x22] = 0;
        scratch[0x23] = 0;
        scratch[0x24] = 0;
        scratch[0x25] = 0;
        scratch[0x26] = 0;
        scratch[0x27] = 0;
        scratch[0x28] = 0;
        scratch[0x29] = 0;
        scratch[0x2a] = 0;
        scratch[0x2b] = 0;
        scratch[0x2c] = 0;
        scratch[0x2d] = 0;
        scratch[0x2e] = 0;
        scratch[0x2f] = 0;
        scratch[0x30] = 0;
        scratch[0x31] = 0;
        scratch[0x32] = 0;
        scratch[0x33] = 0;
        scratch[0x34] = 0;
        scratch[0x35] = 0;
        scratch[0x36] = 0;
        scratch[0x37] = 0;
        scratch[0x38] = 0;
        scratch[0x39] = 0;
        scratch[0x3a] = 0;
        scratch[0x3b] = 0;
        scratch[0x3c] = 0;
        scratch[0x3d] = 0;
        scratch[0x3e] = 0;
        scratch[0x3f] = 0;
        scratch[0x40] = 0;
        scratch[0x41] = 0;
        scratch[0x42] = 0;
        scratch[0x43] = 0;
        scratch[0x44] = 0;
        scratch[0x45] = 0;
        scratch[0x46] = 0;
        scratch[0x47] = 0;
        scratch[0x48] = 0;
        scratch[0x49] = 0;
        scratch[0x4a] = 0;
        scratch[0x4b] = 0;
        scratch[0x4c] = 0;
        scratch[0x4d] = 0;
        scratch[0x4e] = 0;
        scratch[0x4f] = 0;
        scratch[0x50] = 0;
        scratch[0x51] = 0;
        scratch[0x52] = 0;
        scratch[0x53] = 0;
        scratch[0x54] = 0;
        scratch[0x55] = 0;
        scratch[0x56] = 0;
        scratch[0x57] = 0;
        scratch[0x58] = 0;
        scratch[0x59] = 0;
        scratch[0x5a] = 0;
        scratch[0x5b] = 0;
        scratch[0x5c] = 0;
        scratch[0x5d] = 0;
        scratch[0x5e] = 0;
        scratch[0x5f] = 0;
        scratch[0x60] = 0;
        scratch[0x61] = 0;
        scratch[0x62] = 0;
        scratch[0x63] = 0;
        scratch[0x64] = 0;
        scratch[0x65] = 0;
        scratch[0x66] = 0;
        scratch[0x67] = 0;
        scratch[0x68] = 0;
        scratch[0x69] = 0;
        scratch[0x6a] = 0;
        scratch[0x6b] = 0;
        scratch[0x6c] = 0;
        scratch[0x6d] = 0;
        scratch[0x6e] = 0;
        scratch[0x6f] = 0;
        scratch[0x70] = 0;
        scratch[0x71] = 0;
        scratch[0x72] = 0;
        scratch[0x73] = 0;
        scratch[0x74] = 0;
        scratch[0x75] = 0;
        scratch[0x76] = 0;
        scratch[0x77] = 0;
        scratch[0x78] = 0;
        scratch[0x79] = 0;
        scratch[0x7a] = 0;
        scratch[0x7b] = 0;
        scratch[0x7c] = 0;
        scratch[0x7d] = 0;
        scratch[0x7e] = 0;
        scratch[0x7f] = 0;
        scratch[0x80] = 0;
        scratch[0x81] = 0;
        ((&::nfs::platform::input::MapKey))(
            At<unsigned>(record, 4), 3);

        void* const keyboard = input::KeyboardRegistrationStorage();
        const unsigned char* const state =
            reinterpret_cast<const unsigned char* NFS_THISCALL (*)(
                void*, wchar_t*, int, int)>(
                (*reinterpret_cast<void***>(keyboard))[1])(
                keyboard, reinterpret_cast<wchar_t*>(scratch), 0x104, 0);

        const unsigned key = ((&::nfs::platform::input::MapKey))(
            At<unsigned>(record, 4), 3);
        typed = ((&::nfs::platform::input::KeyText))(
            key, 0, state, reinterpret_cast<wchar_t*>(scratch), 0x104, 0);

        if (typed != 0) {
            ::nfs::CodeAt<NarrowFn>(0x0057e8a0)(
                text, size, reinterpret_cast<const wchar_t*>(scratch));
        }

        const char first = text[0];
        if (first != ' ' && first != '\b' && first != '\t' && first != '\r' &&
            typed != 0) {
            return;
        }
    }

    const unsigned key = ::nfs::CodeAt<NameOfFn>(0x00627ce0u)(record);
    if (key != 0) {
        ::nfs::CodeAt<AppendFn>(0x0056bc30u)(text, size, key);
    }
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00627ff0, nfs::init::DescribeBinding_627ff0);
NFS_DIAGNOSTIC_CODE(0x00627ff0, nfs::init::DescribeBinding_627ff0);
