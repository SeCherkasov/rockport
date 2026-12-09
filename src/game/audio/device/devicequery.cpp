#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int OpenDevice_81b1ce(void* first, int second);
}  // namespace nfs::audio



// A device query of the sound library whose answer is only trimmed and then
// dropped (a print stripped from the release build).

namespace nfs::audio {

// 0x0081B1CE, cdecl, two words: the library guard in front of 0x0081F9FB,
// which fills `buffer`.
using Query4aff60Fn = int(void* buffer, int size);
// 0x00460C50 bStrLen and 0x00460C70 bStrCpy, cdecl.
using Length4aff60Fn = unsigned(const char* text);
using Copy4aff60Fn = char*(char* into, const char* from);

// 0x004AFF60, 91 bytes. A frame of 0x1FC0 bytes (`_alloca_probe`): the
// 0x1FA0-byte buffer at its +0x20 is filled by 0x0081B1CE, the eight words
// below it are zeroed, and bStrCpy copies from 1 + length bytes past the
// start of those words into them -- the last 31 characters of a long
// answer, an empty string for a short one. Nothing is kept. Nothing in the
// image calls it. Cdecl, bare `ret`.
void Query_4aff60() {
    unsigned char frame[0x1fc0];
    char* const tail = reinterpret_cast<char*>(frame);
    char* const buffer = reinterpret_cast<char*>(frame + 0x20);
    ::nfs::Named<Query4aff60Fn>(&::nfs::audio::OpenDevice_81b1ce)(buffer, 0x1fa0);
    ::nfs::FillWords(tail, 0u, 8u);
    const unsigned length = ::nfs::CodeAt<Length4aff60Fn>(0x00460c50u)(buffer);
    ::nfs::CodeAt<Copy4aff60Fn>(0x00460c70u)(tail, tail + 1 + length);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004AFF60, nfs::audio::Query_4aff60);
NFS_DIAGNOSTIC_CODE(0x004AFF60, nfs::audio::Query_4aff60);
