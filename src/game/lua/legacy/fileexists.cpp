#include "core/original_data/shared/text_tokens.h"
#include "game/file/streams/registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"




// Whether a file opens (zPlatform.obj).

namespace nfs::lua {
namespace {

// 0x007C9790, fopen (msvc/crtmisc.cpp): cdecl, two words.
// 0x007C94F0, fclose (msvc/fclose.cpp): cdecl, one word.
using Close6c0420Fn = int(void* stream);

}  // namespace

// 0x006C0420, 37 bytes. Opens the file with mode "rb" (0x008A4814); on
// failure answers 0 (eax is the null stream, `xor al,al`), otherwise closes
// it and answers 1 (`mov al,1` over fclose's zero). Cdecl, one word, bare
// `ret`.
unsigned FileExists_6c0420(const char* file) {
    void* const stream = ::nfs::file::StreamService::OpenDefaultSharing(
        file, reinterpret_cast<const char*>(NFS_AT(binaryReadFileMode)));
    if (stream == nullptr) {
        return 0u;
    }
    ::nfs::file::StreamService::Close(static_cast<::nfs::file::Stream*>(stream));
    return 1u;
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x006c0420, nfs::lua::FileExists_6c0420);
NFS_DIAGNOSTIC_CODE(0x006c0420, nfs::lua::FileExists_6c0420);
