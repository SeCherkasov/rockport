#include "game/car/render/indexed_skin_pixels.h"
#include "game/car/render/skin_palette_quantizer.h"
#include "game/math/precision_arithmetic.h"
#include <algorithm>
#include <bit>
namespace nfs::car {
namespace {
unsigned Blend(const unsigned* colours,const float* weights,int count,unsigned char largest) {
    return world::GetBlendColour(reinterpret_cast<const unsigned char*>(colours),weights,count,largest);
}
unsigned Swap(unsigned colour) {
    return (colour&0xff00ff00u)|((colour&255u)<<16)|((colour>>16)&255u);
}
}
void ComposeIndexedSkinPixels(IndexedSkinImage& image,unsigned ground,const unsigned (&keys)[4],
    std::span<const IndexedSkinLayer> layers,SkinMarkerTable& markers,
    IndexedSkinWorkspace& workspace,SkinPaletteQuantizer& quantizer) {
    const int size=int(image.width)*image.height;
    if(!markers.initialized) {
        constexpr unsigned colours[]{0xbf0000ffu,0xbf00ff00u,0xbfff0000u,0xbfff00ffu};
        int found[4]{-1,-1,-1,-1};
        for(unsigned k=0;k<4;++k)
            for(unsigned j=0;j<256;++j)
                if(image.palette[j]==colours[k]) { found[k]=int(j);break; }
        for(auto& positions:markers.positions) positions.clear();
        for(int i=0;i<size;++i) {
            unsigned k=0;
            while(k<4&&image.pixels[i]!=found[k]) ++k;
            if(k<4) {
                image.pixels[i]=static_cast<unsigned char>(k+1);
                markers.positions[k].push_back(i);
            } else image.pixels[i]=0;
        }
        markers.initialized=true;
    } else std::fill_n(image.pixels,size,0);
    image.palette[0]=ground;
    for(unsigned k=0;k<4;++k) image.palette[k+1]=keys[k];
    int pending=0;
    for(int pixel=0;pixel<size;++pixel) {
        unsigned current=image.palette[image.pixels[pixel]];
        for(const auto& layer:layers) {
            if(!layer.enabled) continue;
            const unsigned index=layer.pixels[pixel];
            unsigned colour=layer.palette[index];
            const unsigned alpha=(layer.maskPalette[layer.mask[pixel]]>>16)&255u;
            if(layer.colourised&&alpha) colour=world::RemapColour(colour,layer.colours);
            if(alpha>127) {
                image.pixels[pixel]=static_cast<unsigned char>(index+5);
                current=colour;
            } else if(alpha) {
                const float share=float(alpha)*0x1p-7f;
                const float weights[]{share,1.0f-share};
                const unsigned pair[]{colour,current};
                workspace.blends[pending]=Blend(pair,weights,2,0);
                workspace.spots[pending]={static_cast<std::int16_t>(pixel%image.width),static_cast<std::int16_t>(pixel/image.width)};
                ++pending;
                if(pending>=0xc000) --pending;
                image.pixels[pixel]=255;
            }
        }
    }
    int cursor=5;
    for(const auto& layer:layers) {
        for(int j=0;j<layer.paletteCount;++j)
            image.palette[cursor+j]=layer.colourised?world::RemapColour(layer.palette[j],layer.colours):layer.palette[j];
        cursor+=layer.paletteCount;
    }
    if(pending) {
        const int room=255-cursor;
        if(pending<room) {
            for(int i=0;i<pending;++i) {
                const auto spot=workspace.spots[i];
                image.pixels[int(spot.row)*image.width+spot.column]=static_cast<unsigned char>(cursor+i);
                image.palette[cursor+i]=workspace.blends[i];
            }
        } else {
            quantizer.Initialize(workspace.blends,pending*4,room,20);
            quantizer.Learn();
            for(int i=0;i<quantizer.count;++i) {
                for(unsigned channel=0;channel<4;++channel) quantizer.rows[i][channel]>>=4;
                quantizer.rows[i][4]=i;
            }
            for(int i=0;i<room;++i) {
                unsigned packed=0;
                if(i<quantizer.count)
                    for(unsigned channel=0;channel<4;++channel)
                        packed|=(unsigned(quantizer.rows[i][channel])&255u)<<(channel*8);
                image.palette[cursor+i]=packed;
            }
            quantizer.BuildIndex();
            for(int i=0;i<pending;++i) {
                const auto spot=workspace.spots[i];
                auto& pixel=image.pixels[int(spot.row)*image.width+spot.column];
                if(pixel!=255) continue;
                const unsigned colour=workspace.blends[i];
                const int nearest=quantizer.Search(colour&255u,(colour>>8)&255u,(colour>>16)&255u,colour>>24);
                pixel=nearest<room?static_cast<unsigned char>(cursor+nearest):0;
            }
        }
    }
    for(unsigned k=0;k<4;++k)
        for(int position:markers.positions[k])
            image.pixels[position]=static_cast<unsigned char>(k+1);
}
void BlendIndexedWheelPixels(IndexedSkinImage& destination,const unsigned char* source,
    const unsigned* sourcePalette,const unsigned char* mask,const unsigned* maskPalette,unsigned colour) {
    math::WithPrecision([&]<class Real>() {
        for(int step=0;step<16;++step) {
            const auto scaled=math::RoundCalculation<Real>(math::Calculation(step)*0x1.111112p-4f);
            const float weights[]{math::StoreCalculation32(math::RoundCalculation<Real>(1-scaled)),math::StoreCalculation32(scaled)};
            for(unsigned entry=0;entry<16;++entry) {
                const unsigned original=sourcePalette[entry];
                const unsigned colours[]{original,world::ScaleColours(original,colour)};
                const unsigned mixed=Blend(colours,weights,2,0);
                destination.palette[step*16+entry]=((mixed^original)&0x00ffffffu)^original;
            }
        }
    });
    const int size=int(destination.width)*destination.height;
    for(int i=0;i<size;++i)
        destination.pixels[i]=static_cast<unsigned char>((maskPalette[mask[i]]&0xf0u)+source[i]);
}
void BlendTrueColourWheelPixels(unsigned* destination,const unsigned* source,const unsigned* mask,
    int count,unsigned colour) {
    const unsigned swapped=Swap(colour);
    math::WithPrecision([&]<class Real>() {
        for(int i=0;i<count;++i) {
            const unsigned initial=source[i];
            const unsigned alpha=(mask[i]>>8)&255u;
            destination[i]=initial;
            const unsigned taken=source[i];
            const float share=math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(alpha)*std::bit_cast<float>(0x3b808081u)));
            const unsigned blended=world::ScaleColours(taken,swapped);
            destination[i]=blended;
            const float weights[]{math::StoreCalculation32(math::RoundCalculation<Real>(1-math::Calculation(share))),share};
            const unsigned colours[]{taken,blended};
            const unsigned mixed=Blend(colours,weights,2,0);
            destination[i]=((mixed^taken)&0x00ffffffu)^taken;
        }
    });
}
} // namespace nfs::car
namespace nfs::car {
bool ComposeIndexedSkin(IndexedSkinTarget* target,unsigned ground,const unsigned (&keys)[4],
    std::span<const IndexedSkinLayer> layers,SkinMarkerTable& markers,
    IndexedSkinServices& services,SkinPaletteQuantizer& quantizer) {
    if(!target||target->format!=8) return false;
    auto image=services.Lock(target->owner);
    struct Unlock {
        IndexedSkinServices& services;
        IndexedSkinTarget& target;
        ~Unlock() { services.Unlock(target.owner); }
    } unlock{services, *target};
    IndexedSkinWorkspace workspace;
    if(!services.Reserve(workspace)) return false;
    struct Release {
        IndexedSkinServices& services;
        IndexedSkinWorkspace& workspace;
        ~Release() { services.Release(workspace); }
    } release{services, workspace};
    ComposeIndexedSkinPixels(image,ground,keys,layers,markers,workspace,quantizer);
    return true;
}
} // namespace nfs::car
