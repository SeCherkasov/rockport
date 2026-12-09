#include "game/frontend/text/glyph_legacy_output.h"
#if defined(__i386__)
#include "core/hook.h"
#include <cstdint>
namespace nfs::frontend {
// 0x59AC60: retain the original six stack words and the live layout reads.
void NFS_THISCALL EmitGlyphs_59ac60(void* font,void* colours,const unsigned short* text,
                                    void* record,void* transform,void* run,void* trailing) {
    using glyph_legacy::Field;
    FontGlyphLayout layout{Field<unsigned>(record,0x1c),Field<unsigned>(record,0x6c),
                           Field<int>(record,0x70),Field<unsigned>(record,0x74)};
    auto output=glyph_legacy::Output(run);
    DrawFontGlyphRun(*static_cast<FEngFont*>(font),static_cast<const int*>(colours),
                    {text,static_cast<unsigned short>(reinterpret_cast<std::uintptr_t>(text))},
                    layout,static_cast<const unsigned*>(transform),output,trailing);
}
}
NFS_BIND_CODE(0x0059ac60,nfs::frontend::EmitGlyphs_59ac60);
NFS_DIAGNOSTIC_CODE(0x0059ac60,nfs::frontend::EmitGlyphs_59ac60);
#endif
