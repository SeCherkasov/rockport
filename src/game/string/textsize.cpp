#include "core/hook.h"
#include "game/string/string.h"
#include "core/original.h"
#include "core/preserve.h"

// The size of a text with its terminator, the text handed in a register.

namespace nfs::string {
namespace {

// 0x006273E0, 11 bytes. bStrLen (0x00460C50, cdecl, one word, the length
// in eax) of the text in eax, plus one for the terminator. The text
// arrives in eax outside any convention (`push eax` before any write);
// cdecl, bare `ret`, the answer in eax. No call site and no pointer to it
// remain in the image.
unsigned SizeBody_6273e0(const char* text) {
    return str::Length(text) + 1u;
}

}  // namespace

NFS_TAKE_EAX_CDECL_R(0, unsigned, Size_6273e0,
                     ([[maybe_unused]] const char* text), SizeBody_6273e0)

}  // namespace nfs::string

NFS_BIND_CODE(0x006273e0, nfs::string::Size_6273e0);
NFS_DIAGNOSTIC_CODE(0x006273e0, nfs::string::Size_6273e0);
