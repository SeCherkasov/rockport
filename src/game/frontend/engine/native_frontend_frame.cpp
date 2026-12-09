#include "game/frontend/engine/native_frontend_frame.h"
#include "game/frontend/gamepad_icon_mapping.h"
#include "core/config.h"
#include "game/video/playback/native_movie_player.h"

#include "game/frontend/packages/native_package.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/text/glyph_draw.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/scalar/sine.h"
#include "game/render/resources/texture_archive.h"
#include "platform/native_frontend_window.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <functional>
#include <limits>

namespace nfs::frontend::native {
namespace {
using Matrix = std::array<float,16>;
using Colour = std::array<int,4>;
using Vertex = platform::frontend::Vertex;

Matrix Identity() { return {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}; }
Matrix Translation(float x, float y, float z) {
    auto result = Identity(); result[12] = x; result[13] = y; result[14] = z; return result;
}
Matrix Multiply(const Matrix& left, const Matrix& right) {
    Matrix result{};
    // The existing kernel's arguments follow the original transposed ABI;
    // reverse them here to name ordinary row-vector composition.
    math::MultiplyMatrices(result.data(),right.data(),left.data());
    return result;
}
Matrix Rotation(const NativeObject& object) {
    float quaternion[4]{object.FloatAt(0x28), object.FloatAt(0x2c),
                        object.FloatAt(0x30), object.FloatAt(0x34,1)};
    Matrix result;
    math::QuaternionSelfToAffine(quaternion,result.data());
    return result;
}
// 0x005848B0: scale, negative pivot, quaternion, pivot, position in
// row-vector order. The render-table callback 0x00585320 applies this to
// groups too. Only the separate queue placement at 0x005BB9C0 omits scale.
Matrix LocalMatrix(const NativeObject& object, bool queueGroup = false) {
    auto result = Identity();
    if (!queueGroup) {
        result[0] = object.FloatAt(0x38,1);
        result[5] = object.FloatAt(0x3c,1);
        result[10] = object.FloatAt(0x40,1);
    }
    result = Multiply(result,Translation(-object.FloatAt(0x10),-object.FloatAt(0x14),-object.FloatAt(0x18)));
    result = Multiply(result,Rotation(object));
    result = Multiply(result,Translation(object.FloatAt(0x10),object.FloatAt(0x14),object.FloatAt(0x18)));
    return Multiply(result,Translation(object.FloatAt(0x1c),object.FloatAt(0x20),object.FloatAt(0x24)));
}
Colour ObjectColour(const NativeObject& object, const Colour& parent) {
    Colour result;
    for (unsigned channel = 0; channel < 4; ++channel) {
        const int value = std::bit_cast<int>(object.WordAt(channel*4,255));
        result[channel] = (parent[channel]*value+0x80) >> 8;
    }
    return result;
}
std::uint32_t Pack(const Colour& colour) {
    return (static_cast<unsigned>(colour[3]) << 24) |
        (static_cast<unsigned>(colour[0]/2) << 16) |
        (static_cast<unsigned>(colour[1]/2) << 8) | static_cast<unsigned>(colour[2]/2);
}
struct Painter {
    platform::frontend::Window& window;
    Matrix matrix;
    float scale, offsetX, offsetY;
    bool okay = true;
    float left = std::numeric_limits<float>::infinity(), top = left;
    float right = -left, bottom = -left;
    Vertex Point(float x,float y,float z,unsigned colour,float u,float v) {
        const float across = x*matrix[0]+y*matrix[4]+z*matrix[8]+matrix[12];
        const float down = x*matrix[1]+y*matrix[5]+z*matrix[9]+matrix[13];
        const float px = (across+320)*scale+offsetX, py = (down+240)*scale+offsetY;
        left=std::min(left,px); right=std::max(right,px);
        top=std::min(top,py); bottom=std::max(bottom,py);
        // FE/ePoly words are ABGR. BuildFrontendQuad (0x006D1260) swaps
        // their red/blue bytes before the native BGRA vertex declaration.
        const unsigned nativeColour = (colour & 0xff00ff00u) |
            ((colour & 255u) << 16) | ((colour >> 16) & 255u);
        return {px,py,0,nativeColour,u,v};
    }
    void Quad(float x0,float y0,float x1,float y1,float u0,float v0,float u1,float v1,
              const unsigned* colour,void* texture,bool additive=false) {
        Vertex corners[]{Point(x0,y0,0,colour[0],u0,v0),Point(x1,y0,0,colour[1],u1,v0),
                         Point(x1,y1,0,colour[2],u1,v1),Point(x0,y1,0,colour[3],u0,v1)};
        const Vertex triangle[]{corners[0],corners[1],corners[2],corners[0],corners[2],corners[3]};
        okay = window.Draw(triangle,texture,additive) && okay;
    }
    void MaskedQuad(const NativeObject& object,unsigned colour,void* texture,void* mask,
                    const render::TextureAsset& asset) {
        // BuildTexturedQuad_59A060 emits the ordinary unit quad and a second
        // UV rectangle from SA+54/+6C, rotated around SA+84/+88 for fe_mask.
        float uv[4][2]{{object.FloatAt(0x54),object.FloatAt(0x58)},
            {object.FloatAt(0x6c),object.FloatAt(0x58)},
            {object.FloatAt(0x6c),object.FloatAt(0x70)},
            {object.FloatAt(0x54),object.FloatAt(0x70)}};
        const float angle=object.FloatAt(0x8c)*0.01745329238474369f;
        const auto packed=static_cast<unsigned short>(static_cast<int>(double(angle)*10430.378f));
        const float sine=float(math::SineOfPackedAngle(packed)),cosine=float(math::CosineOfPackedAngle(packed));
        const float width=float(asset.width),height=float(asset.height);
        const float uScale=width/float(std::bit_ceil(asset.width));
        const float vScale=height/float(std::bit_ceil(asset.height));
        // RotateCorners56FAE0 works in texture pixels, about half the UV span
        // plus the authored pivot shift, with clockwise positive angles.
        const float originX=(uv[2][0]-uv[0][0])*.5f*uScale+object.FloatAt(0x84)-.5f;
        const float originY=(uv[2][1]-uv[0][1])*.5f*vScale+object.FloatAt(0x88)-.5f;
        for(auto& pair:uv){
            const float x=(pair[0]*uScale-originX)*width,y=(pair[1]*vScale-originY)*height;
            pair[0]=(x*cosine+y*sine)/width+originX;
            pair[1]=(y*cosine-x*sine)/height+originY;
        }
        using Masked=platform::frontend::MaskedVertex;
        const Masked corners[]{
            {Point(-.5f,-.5f,0,colour,object.FloatAt(0x44),object.FloatAt(0x48)),uv[0][0],uv[0][1]},
            {Point(.5f,-.5f,0,colour,object.FloatAt(0x4c,1),object.FloatAt(0x48)),uv[1][0],uv[1][1]},
            {Point(.5f,.5f,0,colour,object.FloatAt(0x4c,1),object.FloatAt(0x50,1)),uv[2][0],uv[2][1]},
            {Point(-.5f,.5f,0,colour,object.FloatAt(0x44),object.FloatAt(0x50,1)),uv[3][0],uv[3][1]}};
        const Masked triangles[]{corners[0],corners[1],corners[2],corners[0],corners[2],corners[3]};
        okay=window.DrawMasked(triangles,texture,mask)&&okay;
    }
};
struct TextPainter {
    Painter& painter;
    void* texture;
    short width,height;
    unsigned transform[16]{};
};
FontTextureExtent FontExtent(void* context,const FEngFont&) {
    auto& text=*static_cast<TextPainter*>(context); return {text.width,text.height};
}
void* FontPolygon(void* context,const FontGlyphQuad& quad,const unsigned* colours,void*) {
    auto& text=*static_cast<TextPainter*>(context);
    text.painter.Quad(quad.across,quad.down,quad.farAcross,quad.farDown,
                      quad.left,quad.top,quad.right,quad.bottom,colours,text.texture);
    return context;
}
void CloseFont(void*) {}
} // namespace

bool FrontendFrame::Render(platform::frontend::Window& window,const NativePackage& package,
                           render::TextureArchive& textures,NativeTextResources& text,
                           video::NativeMoviePlayer* movie, bool showCaptions,
                           render::TextureArchive* supplementalTextures,bool xboxSafeArea,render::TextureArchive* overrideTextures) {
    statistics_={}; bounds_.clear();
    const float scale=std::min(window.Width()/640.0f,window.Height()/480.0f);
    const float offsetX=(window.Width()-640*scale)*0.5f,offsetY=(window.Height()-480*scale)*0.5f;
    bool okay=true;
    struct DrawRecord { const NativeObject* object; Matrix matrix; Colour colour; unsigned depth; };
    std::vector<DrawRecord> records;
    std::function<void(std::size_t,const Matrix&,const Matrix&,const Colour&)> collect;
    collect=[&](std::size_t index,const Matrix& parent,const Matrix& queueParent,const Colour& parentColour) {
        const auto& object=package.Objects()[index];
        // 0x005A46A0 hidden bit and 0x005A45B0 suppressed bit.
        if ((object.flags&0x41u)!=0 || object.WordAt(0xc,255)==0) return;
        const bool group=object.kind==5;
        const auto matrix=Multiply(LocalMatrix(object),parent);
        const auto queueMatrix=group?Multiply(LocalMatrix(object,true),queueParent):queueParent;
        const auto colour=ObjectColour(object,parentColour);
        if (!group) {
            // PlaceAndQueue (0x005B7690) sorts the transformed pivot+offset,
            // rather than the scaled corners of the generated polygon.
            const float x=object.FloatAt(0x10)+object.FloatAt(0x1c);
            const float y=object.FloatAt(0x14)+object.FloatAt(0x20);
            const float z=object.FloatAt(0x18)+object.FloatAt(0x24);
            const float depth=x*queueParent[2]+y*queueParent[6]+z*queueParent[10]+queueParent[14];
            if (!(depth<=0)) records.push_back({&object,matrix,colour,std::bit_cast<unsigned>(depth)});
        }
        for (auto child:object.children) collect(child,matrix,queueMatrix,colour);
    };
    const Colour full{256,256,256,256};
    auto display=Identity();
    if(xboxSafeArea && !movie) {
        // PublishFrontEndMatrices (6E6FB7/6E7011), accepted FEScalingMode=1:
        // the Xbox HUD contracts around the screen centre after FixHUD.
        const bool wide=float(window.Width())/window.Height()>=16.f/9.f;
        display[0]=wide?.92f:.9f;
        display[5]=wide?.92f:14.f/15.f;
    }
    for (auto root:package.Roots()) collect(root,display,Identity(),full);
    // 0x005B3850 sorts unsigned binary32 keys stably; 0x00516390 then
    // publishes that array from the last record to the first.
    std::stable_sort(records.begin(),records.end(),[](const auto& a,const auto& b){return a.depth<b.depth;});
    const unsigned setting = GamepadIcons();
    const unsigned padStyle = window.LastInputWasPad() && setting != 3 ? (setting == 4 ? 3 : setting) : 0;
    for (auto record=records.rbegin();record!=records.rend();++record) {
        const auto& object=*record->object;
        const auto& matrix=record->matrix;
        const auto& colour=record->colour;
        Painter painter{window,matrix,scale,offsetX,offsetY};
        if (movie && object.kind == 7) {
            // EmitTargetQuad_599db0 uses the authored transform and expands the
            // square for FMVWidescreenMode. The native GPU image has no padding.
            if (auto* image = movie->CurrentImage()) {
                constexpr float extent = 0.5f * (16.0f / 9.0f) / (4.0f / 3.0f);
                const unsigned packed = Pack(colour);
                const unsigned corners[]{packed, packed, packed, packed};
                painter.Quad(-extent, -extent, extent, extent, 0, 0, 1, 1, corners, image);
                if (painter.okay) movie->FrameDrawn();
            }
        } else if (movie && !showCaptions) {
            continue;
        } else if (object.kind==1 || object.kind==9 || object.kind==12) {
            unsigned imageKey=object.resourceHash;
            if (object.kind == 1 && padStyle) {
                const unsigned desired=GamepadIconKey(imageKey,padStyle);
                if (desired != imageKey && textures.Image(desired)) imageKey=desired;
            }
            auto* archive=overrideTextures&&overrideTextures->Image(imageKey)?overrideTextures:&textures;
            void* image=archive->Image(imageKey);
            if(!image&&supplementalTextures){image=supplementalTextures->Image(imageKey);archive=supplementalTextures;}
            if (!image) ++statistics_.missingTextures;
            else {
                // Publish_6c68b0 selects SRCALPHA/ONE for TextureInfo +0x56
                // mode 2. FE glows retain their authored additive blend.
                const auto* texture=archive->Find(imageKey);
                const unsigned packed=Pack(colour);
                unsigned colours[]{packed,packed,packed,packed};
                if(object.kind==9) {
                    // EmitCornerColouredQuad59A790 reads four RGBA integer groups
                    // directly from SA+54/64/74/84, ignoring the inherited colour.
                    // Its positions and UVs are the same transformed unit quad as images.
                    if(object.slots.size()<0x94/4){okay=false;continue;}
                    for(unsigned corner=0;corner<4;++corner) {
                        Colour channels;
                        for(unsigned channel=0;channel<4;++channel)
                            channels[channel]=std::bit_cast<int>(object.WordAt(0x54+corner*16+channel*4));
                        colours[corner]=Pack(channels);
                    }
                }
                unsigned maskHash=0;
                if(object.kind==12)for(const auto& record:object.records)
                    if(record.tag==0x314du&&record.bytes.size()>=4)std::memcpy(&maskHash,record.bytes.data(),4);
                if(maskHash){
                    auto* mask=overrideTextures?overrideTextures->Image(maskHash):nullptr;
                    if(!mask)mask=textures.Image(maskHash);
                    if(mask && texture && texture->width && texture->height)
                        painter.MaskedQuad(object,packed,image,mask,*texture);
                    else ++statistics_.missingTextures;
                }else painter.Quad(-0.5f,-0.5f,0.5f,0.5f,
                    object.FloatAt(0x44),object.FloatAt(0x48),
                    object.FloatAt(0x4c,1),object.FloatAt(0x50,1),colours,image,
                    texture && texture->blendType==2);
                ++statistics_.images;
            }
        } else if (object.kind==2) {
            auto* font=text.BindFont(object.resourceHash,textures);
            const auto* asset=font?textures.Find(font->textureKey):nullptr;
            if (!font || !asset || !font->font.texture) ++statistics_.missingFonts;
            else {
                std::u16string string=object.text;
                if ((object.flags&2u)==0 && object.textHash!=0xffffffffu) {
                    if (const char* localized=text.LookupExact(object.textHash)) {
                        std::array<unsigned short,2048> decoded{};
                        text.Widen(localized,decoded);
                        string.assign(reinterpret_cast<const char16_t*>(decoded.data()));
                    }
                }
                unsigned style=object.flags,flags=object.justification;
                int lineAdvance=std::bit_cast<int>(object.lineAdvance);
                unsigned width=object.width;
                // The glyph body samples the preceding UTF16 word even on
                // its first glyph; the original caller supplies frame space.
                std::vector<unsigned short> units;
                units.reserve(string.size()+2); units.push_back(0);
                for (auto unit:string) units.push_back(static_cast<unsigned short>(unit));
                units.push_back(0);
                FontTextRun run{units.data()+1,0};
                if (width && !(flags&0x10u)) {
                    const float measured=static_cast<float>(font->font.MeasureRun(run,style,width,0));
                    if (measured>width) {
                        auto squeeze=Identity(); squeeze[0]=width/measured;
                        painter.matrix=Multiply(squeeze,painter.matrix);
                    }
                }
                FontGlyphLayout layout{style,flags,lineAdvance,width};
                TextPainter context{painter,font->font.texture,static_cast<short>(asset->width),static_cast<short>(asset->height)};
                FontGlyphOutput output{&context,context.transform,FontExtent,FontPolygon,CloseFont};
                const auto identity=Identity(); unsigned words[16]; __builtin_memcpy(words,identity.data(),sizeof(words));
                DrawFontGlyphRun(font->font,colour.data(),run,layout,words,output,nullptr);
                ++statistics_.textFields;
            }
        }
        okay=painter.okay&&okay;
        if (painter.left<=painter.right) bounds_.push_back({object.guid,painter.left,painter.top,painter.right,painter.bottom});
    }
    return okay;
}

std::uint32_t FrontendFrame::HitTest(int x,int y, const std::function<bool(std::uint32_t)>& accepts) const {
    for (auto bound=bounds_.rbegin();bound!=bounds_.rend();++bound)
        if (x>=bound->left && x<=bound->right && y>=bound->top && y<=bound->bottom &&
            (!accepts || accepts(bound->guid))) return bound->guid;
    return 0;
}
} // namespace nfs::frontend::native
