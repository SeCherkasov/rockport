#include "game/render/textures/cube_map_targets.h"
#include "game/render/textures/frontend_textures.h"
#include "game/render/textures/profile_textures.h"
#include "game/frontend/manager/manager.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/textures/white_texture_name.h"
#include "platform/render.h"
#include "platform/render/native.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::str {
int Format(char*, const char*, ...);
unsigned Hash(const char*);
}
namespace nfs::render {
void* GetTextureInfo_503400(unsigned, int, int);

namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return At<T>(reinterpret_cast<void*>(address), 0);
}

struct __attribute__((may_alias)) TextureStorage {
    unsigned char unk_00[0x18];
    void* volatile texture;
};
struct __attribute__((may_alias)) TextureRecord {
    TextureStorage* volatile storage;
    unsigned char unk_04[0x3c];
    unsigned volatile byteCount;
};
static_assert(offsetof(TextureStorage, texture) == 0x18);
static_assert(offsetof(TextureRecord, byteCount) == 0x40);

struct LockedRect {
    int pitch;
    void* bits;
};
static_assert(sizeof(LockedRect) == 8);

// Manual-package ModData/Textures/DYNAMICTEXTURES contains these 24 BGRA8
// 256x256 faces. Their names match the original 006BF5A0 garage-tag lookup.
constexpr const char* kProfileTags[] = {"QRACE", "CAREER", "CSHOP", "CARLOT"};
constexpr const char* kProfileFaces[] = {"XPOS", "XNEG", "YPOS", "YNEG", "ZPOS", "ZNEG"};
constexpr unsigned kProfileEdge = 256;
void* profileCubes[4]{};
void* profileCubeDevice = nullptr;

bool CopyProfileFace(void* cube, unsigned face, void* record) {
    using namespace platform::render;
    if (!record || At<unsigned>(record, 0x40) != kProfileEdge*kProfileEdge*4) return false;
    void* const storage = At<void*>(record, 0);
    if (!storage) return false;
    void* const source = At<void*>(storage, 0x18);
    gpu::ImageDesc desc{};
    if (native::GetImageDescription(source, &desc) != 0 ||
        desc.size.width != kProfileEdge || desc.size.height != kProfileEdge ||
        desc.format != gpu::Format::BGRA8 || desc.levels != 1 ||
        desc.layers != 1 || desc.depth != 1 || desc.samples != 1) return false;
    ImageMapping input{}, output{};
    if (MapTexture(source, 0, &input, MapAccess::Read) != 0) return false;
    if (MapCubeTexture(cube, face, 0, &output, MapAccess::Write) != 0) {
        UnlockTexture(source, 0);
        return false;
    }
    bool copied = input.bits && output.bits && input.pitch >= kProfileEdge*4 &&
                  output.pitch >= kProfileEdge*4;
    if (copied)
        for (unsigned row=0; row<kProfileEdge; ++row)
            __builtin_memcpy(static_cast<unsigned char*>(output.bits)+row*output.pitch,
                static_cast<const unsigned char*>(input.bits)+row*input.pitch, kProfileEdge*4);
    const long outputResult = UnlockCubeTexture(cube, face, 0);
    const long inputResult = UnlockTexture(source, 0);
    return copied && outputResult == 0 && inputResult == 0;
}

using PlatformTagFn = const char* NFS_THISCALL(void*, int);
using LoadTexturesFn = void(const unsigned*, int, void*, void*, int);

::nfs::frontend::FEManager* Manager() { return ::nfs::frontend::FEManager::Current(); }
int CurrentVariant() { return Manager()->GarageType(); }

const char* FaceName(unsigned face) {
    return Global<const char*>(NFS_AT(data_008F9314) + face * 4u);
}

void* FindTexture(unsigned key, int warn) {
    return GetTextureInfo_503400(key, warn, 0);
}
}  // namespace

bool FrontendTextures::PrepareProfileCubes(void* device) {
    using namespace platform::render;
    if (!device || ProfileTexturesState() != ProfileTextureState::Ready) return false;
    if (profileCubeDevice == device) return true;
    void* candidate[4]{};
    bool complete = true;
    for (unsigned variant=0; variant<4 && complete; ++variant) {
        complete = CreateImage(device, {{kProfileEdge,kProfileEdge},gpu::Format::BGRA8,
            1,6,1,false}, &candidate[variant]) == 0 && candidate[variant];
        for (unsigned face=0; face<6 && complete; ++face) {
            char name[40];
            str::Format(name, "%s_%s", kProfileTags[variant], kProfileFaces[face]);
            // A missing authored face must reject preparation, never copy a PC
            // fallback into a partially prepared Xbox cube.
            complete = CopyProfileFace(candidate[variant], face,
                ResolvePreparedProfileTexture(str::Hash(name), nullptr));
        }
    }
    if (!complete) {
        for (void* cube : candidate) if (cube) ReleaseObject(cube);
        return false;
    }
    ReleaseProfileCubes();
    for (unsigned variant=0; variant<4; ++variant) profileCubes[variant]=candidate[variant];
    profileCubeDevice=device;
    return true;
}

void FrontendTextures::ReleaseProfileCubes() {
    for (void*& cube : profileCubes) {
        if (cube) platform::render::ReleaseObject(cube);
        cube=nullptr;
    }
    profileCubeDevice=nullptr;
}

void* FrontendTextures::EnvironmentCube(void* baseline) {
    if (!ProfileTexturesActive() || !Manager()) return baseline;
    switch (CurrentVariant()) {
    case 1: return profileCubes[0];
    case 2: return profileCubes[1];
    case 3: case 4: return profileCubes[2];
    case 5: return profileCubes[3];
    default: return baseline;
    }
}

void FrontendTextures::ResolveDefaults() {
    const unsigned reflectionKey = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008AE888)));
    Global<void*>(NFS_AT(bss_00982B48)) = FindTexture(reflectionKey, 0);
    const unsigned maskKey = str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008AE87C)));
    Global<void*>(NFS_AT(bss_00982B4C)) = FindTexture(maskKey, 0);
    const unsigned whiteKey = str::Hash(WhiteTextureName());
    Global<void*>(NFS_AT(bss_00982B50)) = FindTexture(whiteKey, 0);
}

void FrontendTextures::FormatName(char* destination, int variant, const char* name) {
    const char* const tag = CodeAt<PlatformTagFn>(0x00516e90u)(Manager(), variant);
    str::Format(destination, reinterpret_cast<const char*>(NFS_AT(rdata_008AE88C)), tag, name);
}

unsigned FrontendTextures::TaggedHash(int variant, const char* name) {
    char text[0x40];
    FormatName(text, variant, name);
    return str::Hash(text);
}

void FrontendTextures::QueueCubeMap() {
    if (Global<unsigned char>(NFS_AT(data_008F945B)) == 0) return;
    Global<unsigned char>(NFS_AT(bss_0093E86C)) = 0;
    for (unsigned face = 0; face < 6; ++face) {
        const char* const name = FaceName(face);
        const int variant = CurrentVariant();
        const unsigned key = TaggedHash(variant, name);
        // Streaming retains the existing callback ABI and registration.
        CodeAt<LoadTexturesFn>(0x00508b10u)(&key, 1,
            CodeAddress<void*>(0x006bf5a0u), nullptr, 0);
    }
}

void FrontendTextures::UnloadIfPresent(unsigned key) {
    if (FindTexture(key, 0) != nullptr)
        ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(&key, 1);
}

void FrontendTextures::UnloadCubeMap() {
    for (unsigned face = 0; face < 6; ++face) {
        if (At<int>(Manager(), 0x1c) != 0) {
            void* const manager = Manager();
            const char* const name = FaceName(face);
            const int variant = At<int>(manager, 0x1c);
            UnloadIfPresent(TaggedHash(variant, name));
        }
        if (CurrentVariant() != 0) {
            const char* const name = FaceName(face);
            const int variant = CurrentVariant();
            UnloadIfPresent(TaggedHash(variant, name));
        }
    }
}

void FrontendTextures::CopyCubeFace(unsigned face, const char* name) {
    char text[0x40];
    const int variant = CurrentVariant();
    FormatName(text, variant, name);
    auto& record = *static_cast<TextureRecord*>(FindTexture(str::Hash(text), 1));
    LockedRect source;
    LockedRect destination;
    void* const texture = record.storage->texture;
    platform::render::MapTexture(texture, 0, &source, ::nfs::platform::render::MapAccess::Write);
    const volatile CubeMapTargetSlots& slots = CubeMapTargets::Slots();
    void* const cube = slots.managedTexture;
    platform::render::MapCubeTexture(cube, face, 0, &destination, ::nfs::platform::render::MapAccess::Write);
    const unsigned bytes = record.byteCount;
    CopyBlock(destination.bits, source.bits, bytes);
    void* const unlockedTexture = record.storage->texture;
    platform::render::UnlockTexture(unlockedTexture, 0);
    void* const unlockedCube = slots.managedTexture;
    platform::render::UnlockCubeTexture(unlockedCube, face, 0);
}

void FrontendTextures::OnCubeFaceLoaded() {
    const auto count = static_cast<unsigned char>(
        Global<unsigned char>(NFS_AT(bss_0093E86C)) + 1u);
    Global<unsigned char>(NFS_AT(bss_0093E86C)) = count;
    if (count < 6) return;
    for (unsigned face = 0; face < 6; ++face) CopyCubeFace(face, FaceName(face));
}

void eFixUpTablesPlat() { FrontendTextures::ResolveDefaults(); }
void CopyFrontendTexturesToCube_6bf5a0() { FrontendTextures::OnCubeFaceLoaded(); }
void QueueFrontendTextures_6bf690() { FrontendTextures::QueueCubeMap(); }
void UnloadFrontendTextures_6bf720() { FrontendTextures::UnloadCubeMap(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006bf540, nfs::render::eFixUpTablesPlat);
NFS_DIAGNOSTIC_CODE(0x006bf540, nfs::render::eFixUpTablesPlat);
NFS_BIND_CODE(0x006bf5a0, nfs::render::CopyFrontendTexturesToCube_6bf5a0);
NFS_DIAGNOSTIC_CODE(0x006bf5a0, nfs::render::CopyFrontendTexturesToCube_6bf5a0);
NFS_BIND_CODE(0x006bf690, nfs::render::QueueFrontendTextures_6bf690);
NFS_DIAGNOSTIC_CODE(0x006bf690, nfs::render::QueueFrontendTextures_6bf690);
NFS_BIND_CODE(0x006bf720, nfs::render::UnloadFrontendTextures_6bf720);
NFS_DIAGNOSTIC_CODE(0x006bf720, nfs::render::UnloadFrontendTextures_6bf720);
