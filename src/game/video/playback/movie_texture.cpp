#include "game/egami/image_descriptor.h"
#include "game/egami/shape_elements.h"
#include "game/video/playback/movie_texture.h"
#include "game/video/playback/movie_player.h"
#include "game/runtime/exit_registry.h"
#include "platform/render.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/textures/textureinfoplatinterface.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"

#include <cstddef>
#include <cstdint>

namespace nfs::egami { void* Create_7eada0(void*, unsigned); }
namespace nfs::render { void NFS_THISCALL Init_6ddd90(void*); }
namespace nfs::video { void FillTables_7f996a(); }

// 0x006CAEC0 -- the movie player's frame put into the texture it draws from.
// MoviePlayer::Update passes the shared movie texture record and +0x04
// of the frame in flight.

namespace nfs::video {
struct __attribute__((may_alias)) MovieTextureArguments {
    render::TextureInfoPlatInterface* volatile texture;
    void* volatile frame;
    volatile unsigned unused;
};
static_assert(sizeof(MovieTextureArguments) == 12);
static_assert(offsetof(MovieTextureArguments, frame) == 4);

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template<class T> volatile T& MovieField(void* storage, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(storage) + offset);
}
template<class T> volatile T& MovieGlobal(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
using ImageFormat = unsigned(unsigned);
using CreateImage = void*(void*, unsigned);
void* ImageInfo(void* image) {
    return ::nfs::egami::FindShapeElement(image, ::nfs::egami::ShapeElementKind::Image);
}

struct LockedRect {
    int pitch;
    void* bits;
};
constexpr auto kSurface = NFS_DATA_LOCATION(bss_00982D18);

using ::nfs::copy::MovieTextureBinding;

MovieTextureBinding& SharedTextureBinding() {
    return *reinterpret_cast<MovieTextureBinding*>(::nfs::video::kSharedMovieTextureBinding.Address());
}

MovieTextureBinding* NFS_THISCALL ResetMovieTextureBinding(MovieTextureBinding* binding) {
    for (auto& word : binding->unk_08) word = 0;
    binding->texture = nullptr;
    binding->unk_1c = 0;
    return binding;
}

// The original callback has no teardown, but still occupies an exit slot.
void FinishMovieTextureBinding() {}

int InitializeMovieTextureBinding() {
    ResetMovieTextureBinding(&SharedTextureBinding());
    return runtime::ExitRegistry::RegisterAtExit(&FinishMovieTextureBinding);
}

}  // namespace

static_assert(sizeof(render::TextureInfoPlatInterface) == 0x7C);
constinit render::TextureInfoPlatInterface MovieTexture::playbackRecord_{};

void MovieTexture::CreateImageForFrame(void* frame) {
    const unsigned width = MovieField<unsigned>(ImageInfo(frame), 0x18);
    const unsigned height = MovieField<unsigned>(ImageInfo(frame), 0x1c);
    egami::ImageDescriptor descriptor;
    descriptor.Reset();
    descriptor.flags = 2u;
    const unsigned format = ::nfs::CodeAt<ImageFormat>(0x007eb150u)(0x20u);
    descriptor.width = width;
    const unsigned flags = descriptor.flags;
    descriptor.format = format;
    descriptor.height = height;
    descriptor.unk_28 = 0u;
    descriptor.flags = flags | 0x80u;
    descriptor.unk_84 = 0x40u;
    void* const image = ::nfs::Named<CreateImage>(&::nfs::egami::Create_7eada0)(
        &descriptor, 0x400u);
    MovieGlobal<void*>(NFS_AT(bss_00982D18)) = image;
    ::nfs::video::FillTables_7f996a();
}

void MovieTexture::BindImageTexture(render::TextureInfoPlatInterface* texture,
                                   void* image) {
    const unsigned offset = MovieField<unsigned>(image, 8);
    void* const pixels = offset == 0u ? nullptr :
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(image) + offset);
    const unsigned width = MovieField<unsigned>(ImageInfo(image), 0x18);
    const unsigned height = MovieField<unsigned>(ImageInfo(image), 0x1c);
    render::TextureInfoPlatInterface::InitializeRecord(
        texture, reinterpret_cast<const char*>(NFS_AT(rdata_008B0014)), pixels,
        width, height, 0x20, nullptr, 0, 0, 0, 0);
    void* const record = MovieField<void*>(texture, 0);
    MovieField<unsigned>(record, 0x14) = 0x15u;
    MovieField<unsigned>(record, 8) = 0u;
    MovieField<unsigned>(record, 0xc) = 0u;
    MovieField<unsigned>(record, 0x10) = 0u;
    ::nfs::CodeAt<void()>(0x007ecbbeu)();
    ::nfs::render::Init_6ddd90(texture);
}

void MovieTexture::BindFirstFrameBorrowed(MovieTextureArguments& arguments) {
    auto* const texture = arguments.texture;
    MovieField<void*>(texture, 0) = &SharedTextureBinding();
    // The gate is captured before publishing the texture; callbacks occur later.
    void* const initialImage = MovieGlobal<void*>(NFS_AT(bss_00982D18));
    MovieGlobal<void*>(NFS_AT(bss_00982D1C)) = texture;
    if (initialImage == nullptr) {
        void* const frame = arguments.frame;
        CreateImageForFrame(frame);
    }
    // Creation and table callbacks may replace this published image.
    void* const image = MovieGlobal<void*>(NFS_AT(bss_00982D18));
    BindImageTexture(texture, image);
}

void MovieTexture::BindFirstFrame(render::TextureInfoPlatInterface*, void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [body] "i"(&MovieTexture::BindFirstFrameBorrowed) : "memory");
}

// 0x006CAEC0, 129 bytes. thiscall, `ret 0xc`. Nothing without the surface at
// 0x00982D18. Otherwise the texture at 0x00983E58 is locked whole, the frame
// (third argument) is converted into the surface by 0x005176D0 in the mode
// at 0x008FAF18, and the surface's payload -- the word at its +0x08 is an
// offset from the surface itself, zero meaning none -- is copied into the
// locked bits, `+0x40` of the record (second argument) bytes long, as words
// and then a byte tail. The first argument is not read.
void MovieTexture::Fill(MoviePlayer* player, void* record, void* frame) {
    if (Global<void*>(NFS_LOCATION_ADDRESS(kSurface)) == nullptr) {
        return;
    }
    void* texture = SharedTextureBinding().texture;
    LockedRect locked;
    ::nfs::platform::render::MapTexture(texture, 0u, &locked, ::nfs::platform::render::MapAccess::Write);

    player->PresentFrame(frame,
        Global<void*>(NFS_LOCATION_ADDRESS(kSurface)),
        Global<unsigned>(NFS_AT(data_008FAF18)));

    unsigned char* const surface = Global<unsigned char*>(NFS_LOCATION_ADDRESS(kSurface));
    const unsigned offset = At<unsigned>(surface, 0x8u);
    const void* const payload = offset == 0u ? nullptr : surface + offset;
    ::nfs::CopyBlock(locked.bits, payload, static_cast<unsigned>(static_cast<::nfs::render::TextureInfoPlatInterface*>(record)->field_40));

    texture = SharedTextureBinding().texture;
    ::nfs::platform::render::UnlockTexture(texture, 0u);
}

void NFS_THISCALL FillMovieTexture_6caec0(void* self, void*, void* record, void* frame) {
    MovieTexture::Fill(static_cast<MoviePlayer*>(self), record, frame);
}
}  // namespace nfs::video

NFS_BIND_CODE(0x006caec0, nfs::video::FillMovieTexture_6caec0);
NFS_DIAGNOSTIC_CODE(0x006caec0, nfs::video::FillMovieTexture_6caec0);

NFS_BIND_CODE(0x006E1880, nfs::video::MovieTexture::BindFirstFrame);
NFS_DIAGNOSTIC_CODE(0x006E1880, nfs::video::MovieTexture::BindFirstFrame);

NFS_BIND_CODE(0x005019d0, nfs::video::ResetMovieTextureBinding);
NFS_DIAGNOSTIC_CODE(0x005019d0, nfs::video::ResetMovieTextureBinding);
NFS_BIND_CODE(0x00888e80, nfs::video::InitializeMovieTextureBinding);
NFS_DIAGNOSTIC_CODE(0x00888e80, nfs::video::InitializeMovieTextureBinding);
