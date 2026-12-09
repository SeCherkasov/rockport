#include "game/frontend/screens/owned_dialog_session.h"
#include "game/string/string.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::frontend {
void* NFS_THISCALL feDialogConfig_feDialogConfig(void* self);;
using feDialogConfig_feDialogConfigFn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);

}  // namespace nfs::frontend
namespace nfs::str {
char* CopyN(char* dst, const char* src, unsigned count);
}  // namespace nfs::str



// DialogInterface, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005988B0, 177 bytes. DialogInterface::ShowOneButton: a dialog config
// on the frame (0x56c5e0, 0x240 bytes) gets its text formatted from the
// eighth argument and the argument list in the ninth (0x4643d0), the
// third, fourth and fifth arguments at +0x200, +0x204, +0x208, the sixth
// at +0x21C, +0x220 cleared, the first two at +0x224 and +0x228, 1 at
// +0x22C and the seventh as the byte +0x230, and is shown (0x5983c0),
// whose answer is kept in eax. Cdecl, nine stack words, bare ret.
void* ShowOneButton_5988b0(unsigned first, unsigned second, unsigned third,
                           unsigned button, unsigned fourth, unsigned sixth,
                           unsigned char flag, const char* format,
                           void* arguments) {
    using ConfigFn = void* NFS_THISCALL (void*);
    using FormatFn = int(char*, const char*, void*);
    using ShowFn = void*(void*);
    alignas(4) unsigned char config[0x240];
    ::nfs::Named<::nfs::frontend::feDialogConfig_feDialogConfigFn>(&::nfs::frontend::feDialogConfig_feDialogConfig)(config);
    ::nfs::Named<FormatFn>(&::nfs::str::VSPrintf)(reinterpret_cast<char*>(config), format,
                                  arguments);
    At<unsigned>(config, 0x204) = button;
    At<unsigned>(config, 0x200) = third;
    At<unsigned>(config, 0x224) = first;
    At<unsigned>(config, 0x208) = fourth;
    At<unsigned>(config, 0x21c) = sixth;
    At<unsigned>(config, 0x22c) = 1;
    At<unsigned>(config, 0x220) = 0;
    At<unsigned>(config, 0x228) = second;
    At<unsigned char>(config, 0x230) = flag;
    return ::nfs::frontend::OwnedDialogSession::ShowAs<ShowFn>(config);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005988b0, nfs::frontend::ShowOneButton_5988b0);
NFS_DIAGNOSTIC_CODE(0x005988b0, nfs::frontend::ShowOneButton_5988b0);

namespace nfs::frontend {
namespace {// 0x0056BB80: regparm(3) -- the key arrives in edx and eax is not read.
using FindByHashFn = unsigned NFS_REGPARM3(unsigned unusedEax, unsigned key);
// 0x00460CA0: cdecl, three words. Ours, as nfs::str::CopyN.
using CopyNFn = char*(char* destination, const char* source, unsigned room);
// 0x005988B0: cdecl, nine words -- the `add esp,0x230` below covers the 0x200
// frame and twelve pushed words, three of which belong to the copy.
using Post9Fn = void*(void* first, void* second, void* third, void* fourth,
                      void* fifth, void* sixth, int one, const char* text,
                      void* rest);

}  // namespace

// 0x00598A60. Look a piece of text up by hash, copy it into a frame of its own
// and post it.
//
// cdecl and variadic over six named words; the sixth is the hash and the
// variable part starts one word past it, which is what `lea ecx,[esp+0x228]`
// says once the frame and the pushes are taken off.
//
// The fallback hash 0x9BB9CCC3 is the same one 0x00598C00 uses in
// frontend/postformattedrecord.cpp, and nothing checks whether the second
// lookup found anything either. The copy into 0x200 bytes of frame is what
// gives the text a lifetime past the table it came out of.
//
// The fifth word goes across twice -- `push eax; push eax` at 0x00598AB1 --
// and the constant one between it and the text is an immediate of the
// original's, not anything this body works out.
void* PostLocalisedText_598a60(void* first, void* second, void* third,
                               void* fourth, void* fifth, unsigned hash, ...) {
    char text[0x200];

    unsigned found = ::nfs::Named<FindByHashFn>(&::nfs::frontend::FindByHash)(0, hash);
    if (found == 0) {
        found = ::nfs::Named<FindByHashFn>(&::nfs::frontend::FindByHash)(0, 0x9bb9ccc3u);
    }
    ::nfs::Named<CopyNFn>(&::nfs::str::CopyN)(
        text, reinterpret_cast<const char*>(found), 0x200);

    __builtin_va_list rest;
    __builtin_va_start(rest, hash);
    void* const answer = ::nfs::CodeAt<Post9Fn>(0x005988b0u)(
        first, second, third, fourth, fifth, fifth, 1, text, rest);
    __builtin_va_end(rest);
    return answer;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {// 0x00598AE0: cdecl, twelve words. Ours, as PostFormattedRecord_598ae0 in
// frontend/postformattedrecord.cpp.
using Post12Fn = void*(void* first, void* second, void* third, void* fourth,
                       void* fifth, void* sixth, void* seventh, void* eighth,
                       int one, void* tenth, void* eleventh, void* rest);

}  // namespace

// 0x00598BB0. Ten named words to 0x00598AE0 with a constant one wedged in
// after the eighth.
//
// The order was read off the pushes rather than guessed: the first thing down
// is the address of the eleventh slot, then the tenth and the ninth words,
// then the constant, then the eighth back to the first. Reversed, that is
// first..eighth, one, ninth, tenth, rest -- the constant sits ninth, not
// seventh, and the `add esp,0x30` proves the twelve.
void* PostWithFlag_598bb0(void* first, void* second, void* third, void* fourth,
                          void* fifth, void* sixth, void* seventh,
                          void* eighth, void* ninth, void* tenth, ...) {
    __builtin_va_list rest;
    __builtin_va_start(rest, tenth);
    void* const answer = ::nfs::CodeAt<Post12Fn>(0x00598ae0u)(
        first, second, third, fourth, fifth, sixth, seventh, eighth, 1, ninth,
        tenth, rest);
    __builtin_va_end(rest);
    return answer;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00598a60, nfs::frontend::PostLocalisedText_598a60);
NFS_DIAGNOSTIC_CODE(0x00598a60, nfs::frontend::PostLocalisedText_598a60);
NFS_BIND_CODE(0x00598bb0, nfs::frontend::PostWithFlag_598bb0);
NFS_DIAGNOSTIC_CODE(0x00598bb0, nfs::frontend::PostWithFlag_598bb0);
