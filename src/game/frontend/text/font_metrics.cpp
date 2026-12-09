#include "game/frontend/text/font_metrics.h"
#include "game/math/precision_arithmetic.h"
#include <cstdint>
#if defined(__i386__)
#include "core/hook.h"
#endif
namespace nfs::frontend {
namespace {
template<class T>T Read(const void* object,std::ptrdiff_t offset) {
    return *reinterpret_cast<const volatile T*>(static_cast<const unsigned char*>(object)+offset);
}
template<class Real>math::Calculation UnsignedWidth(unsigned width) {
    math::Calculation value=static_cast<int>(width);
    if(static_cast<int>(width)<0) value=math::RoundCalculation<Real>(value+4294967296.0);
    return value;
}
const void* SearchGlyph(const unsigned char* table,unsigned count,unsigned stride,unsigned short code) {
    while(count!=0) {
        const unsigned char* middle=table+(count>>1)*stride;
        const unsigned short found=Read<unsigned short>(middle,0);
        if(found==code) return middle;
        if(code>found) {table=middle+stride;--count;}
        count>>=1;
    }
    return nullptr;
}
}
// 0x569BF0: the signed direct probe intentionally permits codes below 32.
const void* FindFontGlyph(const void* resource,unsigned code) {
    const unsigned stride=(Read<unsigned>(resource,0xc)&0x40000u)!=0?16u:12u;
    const auto* table=static_cast<const unsigned char*>(resource)+Read<unsigned>(resource,0x14);
    const unsigned count=Read<unsigned short>(resource,0xa);
    const int index=int(static_cast<unsigned short>(code))-0x20;
    if(index<int(count)) {
        const unsigned char* probe=table+std::ptrdiff_t(index)*stride;
        if(Read<unsigned short>(probe,0)==static_cast<unsigned short>(code)) return probe;
    }
    return SearchGlyph(table,count,stride,static_cast<unsigned short>(code));
}
// 0x7E89D0: both packed resource layouts keep their original byte offsets.
int FontKerning(const void* resource,const void* glyph,unsigned code) {
    const unsigned count=Read<unsigned char>(glyph,0xb);
    if(count==0) return 0;
    const auto* rows=static_cast<const unsigned char*>(resource)+Read<unsigned>(resource,0x18);
    const unsigned short wanted=static_cast<unsigned short>(code);
    if((Read<unsigned>(resource,0xc)&0x40000u)!=0) {
        rows+=Read<unsigned short>(glyph,0xc)*4u+4u;
        for(unsigned i=0;i<count;++i)
            if(Read<unsigned short>(rows,i*4u)==wanted) return Read<signed char>(rows,i*4u+2u);
    } else {
        const int total=Read<int>(rows,0);
        for(int i=0;i<total;++i) {
            const unsigned offset=unsigned(i)*4u+4u;
            if(Read<unsigned short>(rows,offset)==wanted &&
               Read<unsigned char>(rows,offset+3u)==Read<unsigned short>(glyph,0))
                return Read<signed char>(rows,offset+2u);
        }
    }
    return 0;
}
unsigned RemapFontCharacter(unsigned code) {
    if(static_cast<unsigned short>(code)>=0xff80u) code&=255u;
    if(static_cast<unsigned short>(code)==0x99) return 0x2122;
    if(static_cast<unsigned short>(code)==0x9c) return 0x153;
    if(static_cast<unsigned short>(code)==0xa0) return 0x20;
    return code;
}
const void* FEngFont::FindGlyph(unsigned code) const {return FindFontGlyph(glyphResource,code);}
int FEngFont::Kerning(const void* glyph,unsigned previous) const {return FontKerning(glyphResource,glyph,previous);}
// 0x586050 returns its integer sum in ST0, without a binary32 spill.
math::Calculation FEngFont::CharacterWidth(unsigned code,unsigned previous,unsigned style) const {
    const unsigned short unit=static_cast<unsigned short>(code);
    if(unit==13 || ((style&0x20u)==0 && (unit==10||unit==94))) return 0;
    code=RemapFontCharacter(code);
    if(static_cast<signed char>(style)<0 && static_cast<unsigned short>(code)==0xa0) {previous=0;code=32;}
    const void* glyph=FindGlyph(code);
    if(glyph==nullptr) return 0;
    const int advance=Read<short>(glyph,0xe);
    const int kern=static_cast<unsigned short>(previous)!=0?Kerning(glyph,previous):0;
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        return math::RoundCalculation<Real>(math::Calculation(kern)+advance);
    });
}
// 0x586130 stores each total as float but compares and returns the held wide sum.
// Its kerning argument is the current unit address, represented by addressKey.
math::Calculation FEngFont::MeasureRun(FontTextRun text,unsigned style,unsigned width,unsigned char cut) const {
    if(text.text==nullptr) return 0;
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        float total=0,atSpace=0;
        math::Calculation wide=0;
        for(unsigned index=0;;++index) {
            const unsigned unit=Read<unsigned short>(text.text,index*2u);
            if(unit==0||unit==10||unit==94) return wide;
            if(unit==32) atSpace=math::StoreCalculation32(wide);
            const unsigned previous=index==0?0:static_cast<unsigned short>(text.addressKey+index*2u);
            wide=math::RoundCalculation<Real>(CharacterWidth(unit,previous,style)+total);
            total=math::StoreCalculation32(wide);
            if(width!=0 && wide>UnsignedWidth<Real>(width) && cut!=0) return atSpace>0?math::Calculation(atSpace):wide;
        }
    });
}
// 0x591F60 reads text[-1] even on the first unit and rounds every addition.
float FEngFont::MeasureWord(const unsigned short* text,unsigned style) const {
    if((style&0x200u)!=0) return 0;
    return math::WithPrecision([&]<class Real>() -> float {
        float total=0;
        const unsigned short* previous=text-1;
        for(;;) {
            const unsigned code=Read<unsigned short>(text,0);
            const unsigned before=static_cast<unsigned short>(Read<short>(previous,0));
            total=math::StoreCalculation32(math::RoundCalculation<Real>(CharacterWidth(code,before,style)+total));
            previous=text++;
            const unsigned next=Read<unsigned short>(text,0);
            if(next==32||next==0||next==10||next==94) return total;
        }
    });
}
#if defined(__i386__)
void* NFS_THISCALL FindGlyph_569bf0(void* resource,unsigned code) {return const_cast<void*>(FindFontGlyph(resource,code));}
float NFS_THISCALL SumOverText_591f60(void* font,const unsigned short* text,unsigned style) {return static_cast<FEngFont*>(font)->MeasureWord(text,style);}
#endif
} // namespace nfs::frontend
#if defined(__i386__)
namespace nfs::sweep22 {
long double NFS_THISCALL CharWidth_586050(void* font,unsigned code,int previous,unsigned style) {
    return static_cast<frontend::FEngFont*>(font)->CharacterWidth(code,unsigned(previous),style);
}
long double NFS_THISCALL MeasureRun_586130(void* font,const unsigned short* text,unsigned style,unsigned width,unsigned char cut) {
    return static_cast<frontend::FEngFont*>(font)->MeasureRun({text,static_cast<unsigned short>(reinterpret_cast<std::uintptr_t>(text))},style,width,cut);
}
}
namespace nfs::egami {
int NFS_THISCALL Lookup_7e89d0(void* resource,const void* glyph,unsigned code) {return frontend::FontKerning(resource,glyph,code);}
}
NFS_BIND_CODE(0x00569bf0,nfs::frontend::FindGlyph_569bf0);
NFS_DIAGNOSTIC_CODE(0x00569bf0,nfs::frontend::FindGlyph_569bf0);
NFS_BIND_CODE(0x00591f60,nfs::frontend::SumOverText_591f60);
NFS_DIAGNOSTIC_CODE(0x00591f60,nfs::frontend::SumOverText_591f60);
NFS_BIND_CODE(0x00586050,nfs::sweep22::CharWidth_586050);
NFS_DIAGNOSTIC_CODE(0x00586050,nfs::sweep22::CharWidth_586050);
NFS_BIND_CODE(0x00586130,nfs::sweep22::MeasureRun_586130);
NFS_DIAGNOSTIC_CODE(0x00586130,nfs::sweep22::MeasureRun_586130);
NFS_BIND_CODE(0x007e89d0,nfs::egami::Lookup_7e89d0);
NFS_DIAGNOSTIC_CODE(0x007e89d0,nfs::egami::Lookup_7e89d0);
#endif
