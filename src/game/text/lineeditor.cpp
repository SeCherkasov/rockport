#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/text/original_data/objects.h"

// The on-screen line editor: HandleTextKey_6d24e0 (text/handletextkey.cpp)
// works only while the word at 0x00982C24 is set and keeps the last
// character at 0x008F9459.

namespace nfs::text {

// 0x006C2500, 18 bytes. Closes the editor: the word at 0x00982C24 cleared
// and the byte at 0x008F9459 set to 1. Cdecl, no words, `ret`.
void CloseLineEditor_6c2500() {
    ::nfs::StoreWordAt<unsigned>(NFS_AT(lineEditorActiveWord), 0u);
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(data_008F9459)) = 1u;
}

}  // namespace nfs::text

NFS_BIND_CODE(0x006c2500, nfs::text::CloseLineEditor_6c2500);
NFS_DIAGNOSTIC_CODE(0x006c2500, nfs::text::CloseLineEditor_6c2500);
