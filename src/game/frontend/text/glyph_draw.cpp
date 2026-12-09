#include "game/frontend/text/glyph_draw.h"
#include "game/frontend/text/font_metrics.h"
#include "game/frontend/text/font_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <cstddef>
namespace nfs::frontend {
namespace {
using namespace font_detail;
template<class T>T Read(const void* object,std::ptrdiff_t offset) {
    return *reinterpret_cast<const volatile T*>(static_cast<const unsigned char*>(object)+offset);
}
template<class Real>Value UnsignedWidth(unsigned width) {
    Value value=static_cast<int>(width);
    if(static_cast<int>(width)<0) value=Arithmetic<Real>::Add(value,4294967296.0);
    return value;
}
template<class Real>float Align(unsigned flags,float value) {
    if((flags&1u)!=0) return math::StoreCalculation32(Arithmetic<Real>::Multiply(Load(value),-0.5));
    if((flags&2u)!=0) return math::StoreCalculation32(-Load(value));
    return 0;
}
}
void* DrawFontGlyph(FEngFont& font,const void* glyph,const volatile float& across,
                    const volatile float& down,const unsigned* colours,FontGlyphOutput& output,void* trailing) {
    const FontTextureExtent texture=output.textureExtent(output.context,font);
    return math::WithPrecision([&]<class Real>() -> void* {
        using Op=Arithmetic<Real>;
        const int originX=Read<unsigned short>(glyph,4),originY=Read<unsigned short>(glyph,6);
        const int width=Read<unsigned char>(glyph,2),height=Read<unsigned char>(glyph,3);
        FontGlyphQuad quad;
        quad.left=math::StoreCalculation32(Op::Divide(originX-1,texture.across));
        quad.right=math::StoreCalculation32(Op::Divide(width+originX+1,texture.across));
        quad.top=math::StoreCalculation32(Op::Divide(originY-1,texture.down));
        quad.bottom=math::StoreCalculation32(Op::Divide(height+originY+1,texture.down));
        const Value span=width<4?4:width;
        quad.across=math::StoreCalculation32(Op::AddMemory(Read<signed char>(glyph,9),across));
        quad.down=math::StoreCalculation32(Op::AddMemory(Op::AddMemory(Read<signed char>(glyph,0xa),font.baseline),down));
        quad.farDown=math::StoreCalculation32(Op::AddMemory(height,quad.down));
        quad.farAcross=math::StoreCalculation32(Op::Add(Load(quad.across),span));
        quad.depth=1;
        return output.addPolygon(output.context,quad,colours,trailing);
    });
}
void DrawFontGlyphRun(FEngFont& font,const int* parts,FontTextRun text,FontGlyphLayout& record,
                       const unsigned* transform,FontGlyphOutput& output,void* trailing) {
    math::WithPrecision([&]<class Real>() {
        using Op=Arithmetic<Real>;
        const int lineAdvance=math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(record.lineAdvance,font.lineAdvanceScale));
        const unsigned flags=record.flags,limit=record.width,style=record.style;
        const unsigned char wrapping=(flags>>4)&1u;
        unsigned packed=unsigned(parts[0]/2)|(unsigned(parts[3])<<8);
        packed=(packed<<8)|unsigned(parts[1]/2);
        packed=(packed<<8)|unsigned(parts[2]/2);
        const unsigned colours[4]={packed,packed,packed,packed};
        const float measured=math::StoreCalculation32(font.MeasureRun(text,style,limit,wrapping));
        const float height=FEngFont::MeasureBlock(&font,text.text,lineAdvance,style,record.width,wrapping);
        float penDown=Align<Real>(flags>>2,height),penAcross=Align<Real>(flags,measured);
        if(font.texture==nullptr) return;
        float lineAcross=penAcross;
        for(unsigned i=0;i<16;++i) output.transform[i]=transform[i];
        unsigned index=0,cursor=1,here=Read<unsigned short>(text.text,0);
        bool dollarGuard=true;
        auto nextLine=[&] {
            const float rest=math::StoreCalculation32(font.MeasureRun(text.Slice(cursor),style,limit,wrapping));
            penAcross=Align<Real>(flags,rest);lineAcross=penAcross;
            penDown=math::StoreCalculation32(Op::AddMemory(Op::AddMemory(Value(lineAdvance),font.lineHeight),penDown));
        };
        while(here!=0) {
            const bool dropped=here==32&&lineAcross==penAcross&&(record.flags&0x10u)!=0;
            if(!dropped) {
                const bool literal=(style&0x20u)!=0;
                bool handled=false;
                if(!literal&&(here==10||here==94)) {
                    if(Read<unsigned short>(text.text,cursor*2u)==0) break;
                    nextLine();handled=true;
                }
                if(!handled&&limit!=0&&here==32&&(record.flags&0x10u)!=0) {
                    const Value word=font.MeasureWord(text.text+cursor-1,record.style);
                    const Value reach=Op::Add(word,Op::Subtract(Load(penAcross),Load(lineAcross)));
                    if(UnsignedWidth<Real>(limit)<reach) {nextLine();handled=true;}
                }
                if(!handled) {
                    if(!literal&&(style&0x800u)==0&&here==36) {
                        if(Read<unsigned short>(text.text,cursor*2u)==36) {++index;++cursor;here=36;dollarGuard=false;}
                        else if(dollarGuard) return;
                    }
                    const unsigned code=RemapFontCharacter(here);
                    const void* glyph=font.FindGlyph(code);
                    const unsigned previous=Read<unsigned short>(text.text,(std::ptrdiff_t(cursor)-2)*2);
                    if(glyph!=nullptr) {
                        const Value lift=previous!=0&&index!=0?font.Kerning(glyph,previous):0;
                        const float across=math::StoreCalculation32(Op::AddMemory(lift,penAcross));
                        DrawFontGlyph(font,glyph,across,penDown,colours,output,trailing);
                        const Value moved=font.CharacterWidth(code,index==0?0:previous,flags);
                        penAcross=math::StoreCalculation32(Op::AddMemory(moved,penAcross));
                    }
                }
            }
            ++index;here=Read<unsigned short>(text.text,cursor*2u);++cursor;
        }
        output.close(output.context);
    });
}
} // namespace nfs::frontend
