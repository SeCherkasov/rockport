#if defined(__x86_64__)
#include "game/math/geometry/rotated_quad.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/sine.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstring>
namespace nfs::math {
    namespace {
        template<class T>T Read(const void*data,unsigned offset) {
            T value;
            std::memcpy(&value,static_cast<const char*>(data)+offset,sizeof value);
            return value;
        }
        template<class T>void Write(void*data,unsigned offset,T value) {
            std::memcpy(static_cast<char*>(data)+offset,&value,sizeof value);
        }
        template<class Real>void Build(void*out,const void*record,float opacityScale,float span,float across,float down,float opacity,float width) {
            const auto round=[](Calculation value) {
                return RoundCalculation<Real>(value);
            };
            const auto store=[](Calculation value) {
                return StoreCalculation32(value);
            };
            const float brightness=Read<float>(record,8);
            const float fade=store(round(round(Calculation(1)-opacity)*brightness));
            if (Read<int>(record,0)==0&&Read<float>(record,12)>span)span=Read<float>(record,12);
            const auto numerator=round(Calculation(span)+across);
            const auto denominator=round(round(Calculation(span)+span)+width);
            const auto fraction=round(numerator/denominator);
            const auto leanScaled=round(round(fraction*Read<float>(record,32))*Calculation(-65536));
            const int lean=IntegerConversion::ToInt32(leanScaled);
            const float half=store(round(Calculation(Read<float>(record,12))*Calculation(0.5)));
            const unsigned short packed=static_cast<unsigned short>(Read<unsigned short>(record,28)-static_cast<unsigned short>(lean));
            const float sine=store(SineOfPackedAngle(packed));
            const Calculation cosine=CosineOfPackedAngle(packed);
            const auto along=round(cosine*half),acrossEdge=round(Calculation(sine)*half);
            const float sum=store(round(along+acrossEdge));
            const auto difference=round(along-acrossEdge);
            const auto centreX=round(Calculation(across)+Read<float>(record,16));
            const float centreY=store(round(Calculation(down)+Read<float>(record,20)));
            const auto alphaValue=brightness<0?round(Calculation(fade)*Calculation(-256)):         round(round(Calculation(fade)*opacityScale)*Calculation(256));
            const unsigned char alpha=static_cast<unsigned char>(IntegerConversion::ToInt32(alphaValue));
            const Calculation x[4]={
                round(centreX-sum),round(centreX+difference),round(Calculation(sum)+centreX),round(centreX-difference)
            };
            const Calculation y[4]={
                round(Calculation(centreY)-difference),round(Calculation(centreY)-sum),round(Calculation(centreY)+difference),round(Calculation(centreY)+sum)
            };
            for (unsigned i=0;i<4;++i) {
                Write(out,i*16,store(x[i]));
                Write(out,i*16+4,store(y[i]));
                Write(out,i*16+8,0x3f7fbe77u);
                for (unsigned c=0;c<3;++c)Write(out,128+i*4+c,Read<unsigned char>(record,24+c));
                Write(out,131+i*4,alpha);
            }
        }
    }
    void BuildRotatedFlareQuad(void*out,const void*record,float opacityScale,float span,float across,float down,float opacity,float width) {
        WithPrecision([&]<class Real>() {
            Build<Real>(out,record,opacityScale,span,across,down,opacity,width);
        });
    }
}
#endif
