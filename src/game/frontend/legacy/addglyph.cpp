#include "game/frontend/text/glyph_legacy_output.h"
#if defined(__i386__)
#include "core/hook.h"
namespace nfs::frontend {
// 0x585D60: the legacy entry borrows the real texture and polygon renderer.
void* NFS_THISCALL AddGlyph_585d60(void* self,const void* glyph,float across,float down,
                                   const unsigned* colours,void* object,void* trailing) {
    auto output=glyph_legacy::Output(object);
    return DrawFontGlyph(*static_cast<FEngFont*>(self),glyph,across,down,colours,output,trailing);
}
}
NFS_BIND_CODE(0x00585d60,nfs::frontend::AddGlyph_585d60);
NFS_DIAGNOSTIC_CODE(0x00585d60,nfs::frontend::AddGlyph_585d60);
#endif
