#include "game/math/sampling/tire_lateral_force_tuning.h"
#include "game/runtime/floating_point_environment.h"
#include "game/world/scenery/scenery_bucket_mode.h"
#include "game/render/device/adapter_tuning_table.h"
#include "game/render/device/render_settings_policy.h"
#include "game/render/device/resources.h"
#include "game/render/device/presentation_record.h"
#include "game/render/geometry/render_pools.h"
#include "game/render/shaders/shader_techniques.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/geometry/quad_buffers.h"
#include "game/render/device/vertex_declarations.h"
#include "game/render/device/occlusion_queries.h"
#include "game/render/geometry/mesh_buffers.h"
#include "game/render/textures/render_targets.h"
#include "platform/resolutions.h"
#include "platform/render.h"
#include "game/render/textures/target_formats.h"
#include "platform/threads.h"
#include "platform/window.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void ProbeDisplayModes_6c1510();
}  // namespace nfs::frontend
namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name, unsigned flags);
}  // namespace nfs::memory
namespace nfs::render {
void ReadRegistrySettings_6c1c00();
void* NFS_STDCALL CreateGraphicsApi_7e7d52(unsigned sdk_version);
}  // namespace nfs::render

// StartPlatform, zSim.obj.

// zSim.obj bodies: platform start-up -- the window, Direct3D and the pools
// the renderer works out of.

namespace nfs::render {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006E69F0, 1095 bytes. Platform start-up. Publishes the tweak values
// through the 100-byte cdecl pair helpers at 0x006E6070..0x006E6460 (two
// words in, eax out), creates the selected native graphics API through
// 0x007E7D52 (stdcall), opens two slot pools with bit 1 of +0x14
// cleared, registers the window class (WNDCLASSEXA, style 0x40, procedure
// 0x006DB6C0, class name 0x008B006C) and creates the window at (100, 100)
// with the client size 0x006C27D0 reports, AdjustWindowRect'ed. The float
// answers of 0x006DD380 and 0x006CB190 go through _ftol2 (0x007C4B80),
// that is truncation through a 64-bit integer; the second is then taken
// as a short. The display mode word is read from 0x009829FC before the
// window exists and reused for the retry. Cdecl, bare `ret`, answers 0.
using Pair6e69f0Fn = unsigned(unsigned first, unsigned second);
using Void6e69f0Fn = void();
using Create6e69f0Fn = void* NFS_STDCALL(unsigned version);
using OpenPool6e69f0Fn = void*(unsigned size, unsigned count,
                              const char* name, unsigned flags);

int StartPlatform_6e69f0() {
    if (NFS_OBJ(bss_00982C34) != 0) {
        NFS_OBJ(data_00901820) = 1;
    }
    ::nfs::world::SceneryBucketRetentionMode() = 1;

    unsigned first[2] = {NFS_AT(data_008F921C, 0x64), NFS_AT(data_00905E9C)};
    const unsigned firstAddress = reinterpret_cast<unsigned>(first);
    ::nfs::CodeAt<Pair6e69f0Fn>(0x006e61c0u)(
        0x87fa2becu,
        ::nfs::CodeAt<Pair6e69f0Fn>(0x006e6230u)(firstAddress, firstAddress));
    NFS_OBJ(bss_00982BD8) =
        ::nfs::Named<Create6e69f0Fn>(&::nfs::render::CreateGraphicsApi_7e7d52)(0x20u);
    ::nfs::CodeAt<Pair6e69f0Fn>(0x006e61c0u)(
        0xa4bb2ee0u, ::nfs::CodeAt<Pair6e69f0Fn>(0x006e6230u)(0x2bu, 0x2bu));
    ::nfs::Named<Void6e69f0Fn>(&::nfs::frontend::ProbeDisplayModes_6c1510)();
    if (NFS_OBJ(data_00901820) == 0) {
        ::nfs::Named<Void6e69f0Fn>(&::nfs::render::ReadRegistrySettings_6c1c00)();
    }
    ::nfs::runtime::FloatingPointEnvironment::ControlWithoutDenormal(3u, 0x8001fu);

    void* const pool = ::nfs::Named<OpenPool6e69f0Fn>(&::nfs::memory::OpenNamedPool_4662e0)(
        4u, 0x400u, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B00A0)), 0u);
    Global<void*>(NFS_AT(bss_00982B7C)) = pool;
    At<unsigned>(pool, 0x14) &= 0xfffffffdu;
    void* const second = ::nfs::Named<OpenPool6e69f0Fn>(&::nfs::memory::OpenNamedPool_4662e0)(
        4u, 0x400u, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B0084)), 0u);
    Global<void*>(NFS_AT(bss_00982B80)) = second;
    At<unsigned>(second, 0x14) &= 0xfffffffdu;

    void* const icon = ::nfs::platform::window::LoadIcon(
        ::nfs::platform::ModuleHandle(nullptr),
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B0078)));
    unsigned wc[12];
    wc[0] = 0x30u;
    wc[1] = 0x40u;
    wc[2] = CodeAddress(0x006db6c0u);
    wc[3] = 0;
    wc[4] = 0;
    wc[5] = reinterpret_cast<unsigned>(
        ::nfs::platform::ModuleHandle(nullptr));
    wc[6] = reinterpret_cast<unsigned>(icon);
    wc[7] = reinterpret_cast<unsigned>(
        ::nfs::platform::window::LoadPointer(nullptr, 0x7f00u));
    wc[8] = 0;
    wc[9] = 0;
    wc[10] = NFS_AT(rdata_008B006C);
    wc[11] = 0;
    ::nfs::platform::window::RegisterClass(wc);
    TargetFormats().presentation = platform::render::gpu::Format::BGRA8;

    if (NFS_OBJ(data_00901820) != 0) {
        const int count = RenderSettingsPolicy::AdapterQuality(
            &DeviceResources::AdapterIdentity());
        NFS_OBJ(bss_00982C00) = count;
        if (count > 3) {
            NFS_OBJ(data_00901808) = 1;
            const short level = static_cast<short>(
                static_cast<long long>(
                    AdapterTuningTable::Lookup(
                        DeviceResources::AdapterIdentity().vendorId,
                        DeviceResources::AdapterIdentity().deviceId)));
            const unsigned value = static_cast<unsigned>(level);
            if (::nfs::CodeAt<Pair6e69f0Fn>(0x006e6070u)(
                    ::nfs::CodeAt<Pair6e69f0Fn>(0x006e6150u)(value, value),
                    0xf4e41267u) != 0x75a5125bu) {
                NFS_OBJ(data_0090181C) = ::nfs::platform::resolutions::DefaultIndex();
            }
        }
    }

    unsigned width;
    unsigned height;
    DeviceResources::ReadConfiguredDimensions(width, height);
    const unsigned w = width;
    const unsigned h = height;
    const unsigned mode =
        ::nfs::platform::resolutions::CurrentRefresh();
    int rect[4];
    rect[0] = 0x64;
    rect[1] = 0x64;
    rect[2] = static_cast<int>(w + 0x64);
    rect[3] = static_cast<int>(h + 0x64);
    Global<unsigned>(NFS_AT(bss_00982BE4)) = w;
    Global<unsigned>(NFS_AT(bss_00982BE8)) = h;
    unsigned tweak[2] = {NFS_AT(data_008F921C, 0x4), reinterpret_cast<unsigned>(&::nfs::math::TireLateralForceTuningSlot())};
    const unsigned tweakAddress = reinterpret_cast<unsigned>(tweak);
    ::nfs::CodeAt<Pair6e69f0Fn>(0x006e62a0u)(
        0x899cc300u,
        ::nfs::CodeAt<Pair6e69f0Fn>(0x006e6310u)(tweakAddress, tweakAddress));
    ::nfs::platform::window::AdjustRect(
        rect, ::nfs::CodeAt<Pair6e69f0Fn>(0x006e6460u)(0x54052d06u,
                                                       0x54052d06u),
        0);
    ::nfs::CodeAt<Pair6e69f0Fn>(0x006e62a0u)(
        0x08dd6704u, ::nfs::CodeAt<Pair6e69f0Fn>(0x006e6310u)(0xdu, 0xdu));
    const unsigned style = ::nfs::CodeAt<Pair6e69f0Fn>(0x006e6460u)(
        0x54052d06u, 0x54052d06u);
    void* const window = ::nfs::platform::window::Create(
        0u, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B006C)),
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B004C, 0x4)), style, rect[0], rect[1],
        rect[2] - rect[0], rect[3] - rect[1], nullptr, nullptr,
        reinterpret_cast<void*>(wc[5]), nullptr);
    Global<void*>(NFS_AT(bss_00982BF4)) = window;
    ::nfs::platform::window::Update(window);
    if (NFS_OBJ(bss_00982BF0) == 0) {
        ::nfs::platform::window::SetPointer(nullptr);
        ::nfs::platform::window::ShowPointer(0);
    }
    ::nfs::platform::window::Focus(Global<void*>(NFS_AT(bss_00982BF4)));
    ::nfs::platform::window::BringToFront(Global<void*>(NFS_AT(bss_00982BF4)));
    ::nfs::platform::window::OuterRect(Global<void*>(NFS_AT(bss_00982BF4)),
                                      reinterpret_cast<void*>(NFS_AT_INT(bss_0093DAA4)));
    ::nfs::platform::window::ClientRect(Global<void*>(NFS_AT(bss_00982BF4)),
                                      detail::ClientAreaStorage());

    DeviceResources::ConfigureDisplayMode(w, h, mode);
    if (DeviceResources::CreateDevice() != 0 &&
        Global<int>(NFS_AT(data_00901808)) > 0) {
        *reinterpret_cast<volatile unsigned*>(NFS_AT(data_00901808)) = 0u;
        *reinterpret_cast<volatile unsigned*>(NFS_AT(data_00901890)) = 0u;
        *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090181C)) = 0u;
        DeviceResources::ConfigureDisplayMode(w, h, mode);
        DeviceResources::CreateDevice();
    }
    ::nfs::CodeAt<Pair6e69f0Fn>(0x006e60e0u)(0x54052d06u, 0x76470817u);
    ::nfs::CodeAt<Pair6e69f0Fn>(0x006e62a0u)(
        0x7514a902u, ::nfs::CodeAt<Pair6e69f0Fn>(0x006e6310u)(1u, 1u));
    void* device = NFS_OBJ(bss_00982BDC, .field_00);
    ::nfs::platform::render::AvailableTextureMemory(device);
    ::nfs::platform::window::Show(Global<void*>(NFS_AT(bss_00982BF4)), 1);
    ::nfs::platform::window::ApplyScreenMode(Global<void*>(NFS_AT(bss_00982BF4)), w, h);
    VertexDeclarations::Create();
    ShaderRegistry::Initialize();
    DeviceResources::InitializeOnce();
    RenderSettingsPolicy::ClampToCapabilities();
    ShaderTechniques::SelectAll();
    RenderPools::OpenDrawPools();
    OcclusionQueries::Initialize(OcclusionQueries::Global());
    RenderTargets::Create();
    device = NFS_OBJ(bss_00982BDC, .field_00);
    ::nfs::platform::render::AvailableTextureMemory(device);

    unsigned start = 0;
    unsigned span = 0x400;
    QuadBuffers::Create(QuadBuffers::Global(), start, span);
    void* const records = ::nfs::Named<OpenPool6e69f0Fn>(&::nfs::memory::OpenNamedPool_4662e0)(
        0x604u, 0x20u, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008AE854)), 0u);
    NFS_OBJ(bss_00982AC0) = records;
    At<unsigned>(records, 0x14) &= 0xfffffffdu;
    ::nfs::CodeAt<Pair6e69f0Fn>(0x006e63f0u)(0x6f876682u, 0x51e6395bu);
    ::nfs::CodeAt<Pair6e69f0Fn>(0x006e61c0u)(
        0x50b6b96eu, ::nfs::CodeAt<Pair6e69f0Fn>(0x006e6230u)(4u, 4u));
    MeshBufferList::Create();
    return 0;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006e69f0, nfs::render::StartPlatform_6e69f0);
NFS_DIAGNOSTIC_CODE(0x006e69f0, nfs::render::StartPlatform_6e69f0);
