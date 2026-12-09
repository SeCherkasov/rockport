#pragma once
#if defined(__i386__)
#include "game/frontend/text/glyph_draw.h"
namespace nfs::frontend::glyph_legacy {
template<class T>T& Field(void* object,unsigned offset) {return *reinterpret_cast<T*>(static_cast<unsigned char*>(object)+offset);}
inline FontTextureExtent TextureExtent(void*,const FEngFont& font) {
    void* const texture=font.texture;
    return {Field<short>(texture,0x44),Field<short>(texture,0x46)};
}
inline void* AddPolygon(void* object,const FontGlyphQuad& quad,const unsigned* colours,void* trailing) {
    using Function=void* NFS_THISCALL(void*,float,float,float,float,float,float,float,float,float,const unsigned*,void*);
    return CodeAt<Function>(0x582660)(object,quad.across,quad.down,quad.farAcross,quad.farDown,
                                    quad.depth,quad.left,quad.top,quad.right,quad.bottom,colours,trailing);
}
inline void Close(void* object) {using Function=void NFS_THISCALL(void*);CodeAt<Function>(0x582c70)(object);}
inline FontGlyphOutput Output(void* object) {
    return {object,&Field<unsigned>(object,0x30),TextureExtent,AddPolygon,Close};
}
} // namespace nfs::frontend::glyph_legacy
#endif
