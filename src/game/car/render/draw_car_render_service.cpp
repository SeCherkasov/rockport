#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/containers/ordered_tree_cursor.h"
#include "game/car/physics/articulation_binding.h"
#include "game/car/render/draw_vehicle_resources.h"
#include "game/car/render/draw_car_render_service.h"
#include "game/car/render/drawcar.h"
#include "game/car/render/car_service_packet.h"
#include "game/car/render/car_light_definitions.h"
#include "game/sim/object.h"
#include "game/stl/trees/tree.h"
#include "game/stl/legacy/nodetraits.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void NFS_THISCALL EraseSubtree_6a6070(void*, void*);
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
template<class T> unsigned* NFS_THISCALL MapIndex(TreeOf<T>*, const unsigned*);
}

namespace nfs::car {
namespace {
constexpr auto kRenderInterfaceOffset = offsetof(DrawCar, field_4c);

[[gnu::naked]] unsigned char NFS_THISCALL ReadVisibility(const void*) {
    asm volatile("movb %c0(%%ecx), %%al\n\tret"
                 :: "i"(offsetof(DrawCar, inView) - kRenderInterfaceOffset));
}

[[gnu::naked]] float NFS_THISCALL ReadDistanceToView(const void*) {
    asm volatile("flds %c0(%%ecx)\n\tret"
                 :: "i"(offsetof(DrawCar, distanceToView) - kRenderInterfaceOffset));
}
}

struct __attribute__((may_alias)) DrawCarPartNode {
    DrawCarPartNode* volatile left;
    DrawCarPartNode* volatile parent;
    DrawCarPartNode* volatile right;
    unsigned key;
    volatile DrawCarWord hideCount;
};

// This view adds semantic names without changing the accepted packet owner.
struct __attribute__((may_alias)) DrawCarTelemetry {
    unsigned table;
    volatile float travel[4];
    volatile float load[4];
    volatile float grip[4];
    volatile float slip[4];
    volatile float steering[2];
    volatile DrawCarWord contactMask;
    volatile DrawCarWord engineState;
    unsigned hiddenParts[3];
    volatile DrawCarWord motionFlags;
    volatile DrawCarWord lightFlags;
    volatile unsigned char visible;
    unsigned char unk_69[3];
    volatile DrawCarWord distanceBits;
    volatile unsigned char flashing;
    unsigned char unk_71[0x13];
    volatile float speedPrimary;
    volatile float speedSecondary;
    volatile DrawCarWord wheelSoundMask;
    volatile float engineValue;
    volatile float extraValues[3];
};
static_assert(offsetof(DrawCarPartNode, key) == 0xc);
static_assert(offsetof(DrawCarPartNode, hideCount) == 0x10);
static_assert(offsetof(DrawCarTelemetry, travel) == 4);
static_assert(offsetof(DrawCarTelemetry, load) == 0x14);
static_assert(offsetof(DrawCarTelemetry, grip) == 0x24);
static_assert(offsetof(DrawCarTelemetry, slip) == 0x34);
static_assert(offsetof(DrawCarTelemetry, steering) == 0x44);
static_assert(offsetof(DrawCarTelemetry, contactMask) == 0x4c);
static_assert(offsetof(DrawCarTelemetry, engineState) == 0x50);
static_assert(offsetof(DrawCarTelemetry, motionFlags) == 0x60);
static_assert(offsetof(DrawCarTelemetry, lightFlags) == 0x64);
static_assert(offsetof(DrawCarTelemetry, visible) == 0x68);
static_assert(offsetof(DrawCarTelemetry, distanceBits) == 0x6c);
static_assert(offsetof(DrawCarTelemetry, flashing) == 0x70);
static_assert(offsetof(DrawCarTelemetry, speedPrimary) == 0x84);
static_assert(offsetof(DrawCarTelemetry, speedSecondary) == 0x88);
static_assert(offsetof(DrawCarTelemetry, wheelSoundMask) == 0x8c);
static_assert(offsetof(DrawCarTelemetry, engineValue) == 0x90);
static_assert(offsetof(DrawCarTelemetry, extraValues) == 0x94);
static_assert(sizeof(DrawCarTelemetry) == sizeof(CarServicePacket));

namespace {
using PartTraits = ::nfs::stl::Node18;
using PartNode = ::nfs::stl::NodeOf<PartTraits>;
using PartTree = ::nfs::stl::TreeOf<PartTraits>;
static_assert(offsetof(PartNode, value) == 0xc);
static_assert(sizeof(PartNode) == 0x18);

template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }

template<class Fn> Fn* Slot(void* object, unsigned offset) {
    auto* const table = *static_cast<void**>(object);
    return *reinterpret_cast<Fn**>(static_cast<unsigned char*>(table) + offset);
}
using ByteQuery = unsigned char NFS_THISCALL(void*);
using ReadyQuery = bool NFS_THISCALL(void*);
using WordQuery = unsigned NFS_THISCALL(void*);
using IntQuery = int NFS_THISCALL(void*);
using WideQuery = long double NFS_THISCALL(void*);
using PlainCall = void NFS_THISCALL(void*);
using WordCall = void NFS_THISCALL(void*, unsigned);
using MaskQuery = bool NFS_THISCALL(void*, unsigned);
using WheelWideQuery = long double NFS_THISCALL(void*, unsigned);
using WheelIntQuery = int NFS_THISCALL(void*, unsigned);
using OutWordQuery = const unsigned* NFS_THISCALL(void*, void*);

PartTree* Tree(DrawCarRenderService& owner) {
    return reinterpret_cast<PartTree*>(&owner.hiddenParts);
}
PartNode** Iterator(volatile DrawCarPartArgument& incoming) {
    return reinterpret_cast<PartNode**>(const_cast<DrawCarWord*>(&incoming.word));
}
DrawCarPartNode* Found(volatile DrawCarPartArgument& incoming) {
    return reinterpret_cast<DrawCarPartNode*>(incoming.word);
}
void ClearFloat(volatile float& value) {
    reinterpret_cast<volatile DrawCarWord&>(value) = 0;
}
// The native float transports deliberately execute FLDS/FSTPS, including
// signalling-NaN quieting. A plain C++ float copy may become MOV instead.
void CopyFloat(volatile float& destination, const volatile float& source) {
    asm volatile("flds %1; fstps %0" : "=m"(destination) : "m"(source) : "st", "memory");
}
void NegateFloat(volatile float& destination, const volatile float& source) {
    asm volatile("flds %1; fchs; fstps %0" : "=m"(destination) : "m"(source) : "st", "memory");
}
long double Magnitude(long double value) {
    return value < NFS_OBJ(sharedFloatZero) ? -value : value;
}

__attribute__((noipa)) bool DispatchService(DrawCarRenderService* owner,
                                           volatile DrawCarServiceArguments* incoming) {
    return owner->HandleService(*incoming);
}
__attribute__((noipa)) bool QueryPart(void* model, volatile DrawCarPartArgument* incoming) {
    return DrawCarRenderService::FromModel(model).IsPartVisible(*incoming);
}
__attribute__((noipa)) void HidePart(void* model, volatile DrawCarPartArgument* incoming) {
    DrawCarRenderService::FromModel(model).HidePart(*incoming);
}
__attribute__((noipa)) void ShowPart(void* model, volatile DrawCarPartArgument* incoming) {
    DrawCarRenderService::FromModel(model).ShowPart(*incoming);
}
}  // namespace

DrawCarRenderService& DrawCarRenderService::FromModel(void* model) {
    return *reinterpret_cast<DrawCarRenderService*>(static_cast<unsigned char*>(model) - 0x54);
}
void* DrawCarRenderService::Model() {
    return reinterpret_cast<unsigned char*>(this) + 0x54;
}

// 693AF0: all paths return a full EAX word, not just an AL predicate.
int DrawCarRenderService::IsHidden() {
    if (forceHidden != 0) return 1;
    void* const source = visibility;
    if (Slot<ByteQuery>(source, 0x88)(source) == 0) return 1;
    return suppressed != 0 ? 1 : 0;
}
void NFS_THISCALL DrawCarRenderService::HideModel(void* model) {
    auto& car = FromModel(model);
    void* const source = car.visibility;
    Slot<PlainCall>(source, 0x84)(source);
    car.forceHidden = 1;
}
void DrawCarRenderService::ReleaseService() {
    void* const model = Model();
    Slot<PlainCall>(model, 0x64)(model);
    void* const task = service;
    if (task != nullptr) {
        reinterpret_cast<::nfs::sim::SimObject*>(this)->CloseService(task);
        service = nullptr;
    }
}
bool DrawCarRenderService::HandleService(volatile DrawCarServiceArguments& incoming) {
    const unsigned task = incoming.task;
    if (task != reinterpret_cast<unsigned>(service)) return false;
    void* const model = Model();
    if (Slot<ReadyQuery>(model, 0x24)(model)) {
        packetVisible = 0;
        return false;
    }
    // 693B8C reads the original second word only after the ready callback.
    Slot<WordCall>(this, 0x2c)(this, incoming.packet);
    return true;
}
bool DrawCarRenderService::IsPartVisible(volatile DrawCarPartArgument& incoming) {
    const unsigned* const key = reinterpret_cast<const unsigned*>(incoming.word);
    ::nfs::stl::Find<PartTraits>(Tree(*this), Iterator(incoming), key);
    return Found(incoming) == hiddenParts.head;
}
void DrawCarRenderService::HidePart(volatile DrawCarPartArgument& incoming) {
    const unsigned* const key = reinterpret_cast<const unsigned*>(incoming.word);
    ::nfs::stl::Find<PartTraits>(Tree(*this), Iterator(incoming), key);
    DrawCarPartNode* const node = Found(incoming);
    if (node == hiddenParts.head) {
        *::nfs::stl::MapIndex<PartTraits>(Tree(*this), key) = 1;
    } else {
        node->hideCount = node->hideCount + 1u;
    }
}
void DrawCarRenderService::ShowPart(volatile DrawCarPartArgument& incoming) {
    const unsigned* const key = reinterpret_cast<const unsigned*>(incoming.word);
    ::nfs::stl::Find<PartTraits>(Tree(*this), Iterator(incoming), key);
    DrawCarPartNode* const node = Found(incoming);
    if (node == hiddenParts.head) return;
    const unsigned remaining = node->hideCount - 1u;
    node->hideCount = remaining;
    if (static_cast<int>(remaining) > 0) return;
    ::nfs::stl::Erase<PartTraits>(Tree(*this), Iterator(incoming), reinterpret_cast<PartNode*>(node));
}
void DrawCarRenderService::ReleaseChildModels() {
    DrawVehicleResources::ResetChildModels(Model());
    ::nfs::stl::EraseSubtree_6a6070(&hiddenParts, hiddenParts.head->parent);
    DrawCarPartNode* head = hiddenParts.head;
    head->parent = head;
    head = hiddenParts.head;
    hiddenParts.count = 0;
    head->left = head;
    head = hiddenParts.head;
    head->right = head;
}

void DrawCarRenderService::CapturePacketState(DrawCarTelemetry& packet) {
    packetVisible = packet.visible;
    distanceBits = packet.distanceBits;
    void* const source = state;
    if (source != nullptr) {
        const int kind = Slot<IntQuery>(source, 0x14)(source);
        if (kind > 0 && kind <= 2) packet.flashing = 1;
    }
}
void DrawCarRenderService::PublishEffectMaps(DrawCarTelemetry& packet) {
    auto* entry = CarLightDefinitions::Records();
    unsigned firstMask = entry->flags;
    while (firstMask != 0) {
        if (entry->unk_18 != 0) {
            void* const filter = lights;
            if (filter != nullptr && Slot<MaskQuery>(filter, 4)(filter, firstMask)) {
                const unsigned mask = entry->flags;
                packet.lightFlags = packet.lightFlags | mask;
            } else {
                void* const source = motion;
                const bool enabled = Slot<MaskQuery>(source, 0x9c)(source, entry->flags);
                const unsigned mask = entry->flags;
                const unsigned flags = packet.motionFlags;
                packet.motionFlags = enabled ? flags | mask : flags & ~mask;
            }
        }
        ++entry;
        firstMask = entry->flags;
    }
}
void DrawCarRenderService::PublishArticulationSpeed(DrawCarTelemetry& packet) {
    void* const source = body;
    void* const list = *reinterpret_cast<void* const*>(static_cast<unsigned char*>(source) + 4);
    auto* const articulation = static_cast<unsigned char*>(
        ::nfs::stl::SortedFindValue8(list, CodeAddress(0x00622540u)));
    if (articulation != nullptr && ::nfs::car::ArticulationRegistry::IsJoined(articulation + 8)) {
        reinterpret_cast<volatile DrawCarWord&>(packet.speedPrimary) = 0;
        reinterpret_cast<volatile DrawCarWord&>(packet.speedSecondary) = 0;
    } else {
        void* const sourceWheels = wheels;
        if (sourceWheels == nullptr) return;
        const long double speed = Slot<WideQuery>(sourceWheels, 0x74)(sourceWheels);
        // 6B7090..6B7096 publishes twice from the same wide ST0, in this order.
        asm volatile("fsts %0; fstps %1"
            : "=m"(packet.speedSecondary), "=m"(packet.speedPrimary) : "t"(speed) : "st", "memory");
    }
}
void DrawCarRenderService::PublishEngineState(DrawCarTelemetry& packet) {
    void* const source = engine;
    if (source != nullptr) {
        unsigned scratch;
        packet.engineState = *Slot<OutWordQuery>(source, 0x20)(source, &scratch);
        void* const again = engine;
        packet.engineValue = Slot<WideQuery>(again, 0x14)(again);
    }
}
void DrawCarRenderService::PublishHiddenParts(CarServicePacket& packet) {
    DrawCarPartNode* const initialHead = hiddenParts.head;
    void* part = initialHead->left;
    if (part == initialHead) return;
    do {
        packet.HidePart(&static_cast<DrawCarPartNode*>(part)->key);
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&part)->Next(
            ::nfs::containers::OrderedTreeNilByte::Byte15);
    } while (part != hiddenParts.head);
}
void DrawCarRenderService::PublishWheels(DrawCarTelemetry& packet) {
    if (wheels == nullptr) return;
    void* const sourceBody = body;
    Slot<PlainCall>(sourceBody, 0x54)(sourceBody);
    void* sourceWheels = wheels;
    if (Slot<WordQuery>(sourceWheels, 8)(sourceWheels) == 0) return;
    unsigned wheel = 0;
    do {
        sourceWheels = wheels;
        Slot<WordCall>(sourceWheels, 0x48)(sourceWheels, wheel);
        sourceWheels = wheels;
        Slot<WordCall>(sourceWheels, 0x10)(sourceWheels, wheel);
        sourceWheels = wheels;
        const long double turn = Slot<WheelWideQuery>(sourceWheels, 0x58)(sourceWheels, wheel) *
            NFS_OBJ(sharedFullTurnRadians);
        // The first bound sees wide ST0 after the independent F32 publication.
        volatile float turnSlot = turn;
        volatile float angle;
        if (!(turn < NFS_OBJ(rdata_008AABD4))) {
            angle = NFS_OBJ(rdata_008AABD4);
        } else if (NFS_OBJ(sharedNegativePi) > turnSlot) {
            reinterpret_cast<volatile DrawCarWord&>(angle) = 0xc0490fdbu;
        } else {
            CopyFloat(angle, turnSlot);
        }

        // One held wheel interface serves these three queries; all subsequent
        // queries load the current interface again, just as the native does.
        void* const heldWheels = wheels;
        volatile float first = Slot<WheelWideQuery>(heldWheels, 0x28)(heldWheels, wheel);
        const long double second = Slot<WheelWideQuery>(heldWheels, 0x64)(heldWheels, wheel);
        volatile float difference = first - second;
        const long double third = Slot<WheelWideQuery>(heldWheels, 0x68)(heldWheels, wheel);
        volatile float travel = third + difference;
        sourceWheels = wheels;
        volatile float load = Slot<WheelWideQuery>(sourceWheels, 0x50)(sourceWheels, wheel);
        sourceWheels = wheels;
        volatile float scale = Slot<WheelWideQuery>(sourceWheels, 0x68)(sourceWheels, wheel);
        volatile float slip;
        volatile float grip;
        ClearFloat(slip);
        ClearFloat(grip);
        bool touching = false;
        sourceWheels = wheels;
        if (Slot<MaskQuery>(sourceWheels, 0x24)(sourceWheels, wheel)) {
            sourceWheels = wheels;
            grip = Magnitude(Slot<WheelWideQuery>(sourceWheels, 0x38)(sourceWheels, wheel));
            sourceWheels = wheels;
            volatile float lateral = Magnitude(Slot<WheelWideQuery>(sourceWheels, 0x30)(sourceWheels, wheel));
            sourceWheels = wheels;
            const long double limit = Slot<WheelWideQuery>(sourceWheels, 0x34)(sourceWheels, wheel);
            const float side = lateral;
            if (side > limit) slip = side - limit;
            else ClearFloat(slip);
            touching = true;
        }

        unsigned index;
        if (wheel < 2u) {
            index = wheel & 1u;
            NegateFloat(packet.steering[index], angle);
        } else {
            index = (~wheel & 1u) | 2u;
        }
        void* const sourceSound = sound;
        if (sourceSound != nullptr && Slot<WheelIntQuery>(sourceSound, 4)(sourceSound, wheel) == 2) {
            packet.wheelSoundMask = packet.wheelSoundMask | (1u << index);
        }
        CopyFloat(packet.slip[index], slip);
        packet.load[index] = static_cast<long double>(scale) * load;
        CopyFloat(packet.travel[index], travel);
        CopyFloat(packet.grip[index], grip);
        const unsigned contacts = packet.contactMask;
        packet.contactMask = touching ? contacts | (1u << index) : contacts & ~(1u << index);
        ++wheel;
        sourceWheels = wheels;
    } while (wheel < Slot<WordQuery>(sourceWheels, 8)(sourceWheels));
}
void DrawCarRenderService::PublishExtraState(DrawCarTelemetry& packet) {
    void* const source = extra;
    if (source != nullptr) {
        packet.extraValues[0] = Slot<WideQuery>(source, 0x2c)(source);
        void* const second = extra;
        packet.extraValues[1] = Slot<WideQuery>(second, 0x30)(second);
        void* const third = extra;
        packet.extraValues[2] = Slot<WideQuery>(third, 0x34)(third);
    }
}
void DrawCarRenderService::FillPacket(CarServicePacket& packet) {
    auto& telemetry = reinterpret_cast<DrawCarTelemetry&>(packet);
    CapturePacketState(telemetry);
    PublishEffectMaps(telemetry);
    PublishArticulationSpeed(telemetry);
    PublishEngineState(telemetry);
    PublishHiddenParts(packet);
    PublishWheels(telemetry);
    PublishExtraState(telemetry);
}

int NFS_THISCALL IsDrawCarHidden(void* model) {
    return DrawCarRenderService::FromModel(model).IsHidden();
}
void NFS_THISCALL ReleaseDrawCarService(void* model) {
    DrawCarRenderService::FromModel(model).ReleaseService();
}
void NFS_THISCALL ReleaseDrawCarChildModels(void* model) {
    DrawCarRenderService::FromModel(model).ReleaseChildModels();
}
void NFS_THISCALL FillDrawCarServicePacket(DrawCarRenderService* owner, CarServicePacket* packet) {
    owner->FillPacket(*packet);
}

// These four fronts borrow genuine incoming cells. The service reads its
// second cell after a callback; the three part entries publish iterators into
// their first cell. A private C++ copy would change that physical contract.
#define DRAW_CAR_BORROW_FRONT(target, bytes) \
    asm volatile( \
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;" \
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;" \
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;" \
        "call %P[body]; addl $8,%%esp; leave;" \
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $" #bytes \
        : : [body] "i"(target) : "memory")

__attribute__((naked)) bool NFS_THISCALL HandleDrawCarService(DrawCarRenderService*, unsigned, unsigned) {
    DRAW_CAR_BORROW_FRONT(&DispatchService, 8);
}
__attribute__((naked)) bool NFS_THISCALL IsDrawCarPartVisible(void*, const unsigned*) {
    DRAW_CAR_BORROW_FRONT(&QueryPart, 4);
}
__attribute__((naked)) void NFS_THISCALL HideDrawCarPart(void*, const unsigned*) {
    DRAW_CAR_BORROW_FRONT(&HidePart, 4);
}
__attribute__((naked)) void NFS_THISCALL ShowDrawCarPart(void*, const unsigned*) {
    DRAW_CAR_BORROW_FRONT(&ShowPart, 4);
}
#undef DRAW_CAR_BORROW_FRONT
// The original tables publish distinct entry points for the two pooled
// storage variants, even where they now share the same deletion body.
enum class DrawCarDeletionTable {
    Standard,
    AlternateStandard,
    Extended,
    AlternateExtended,
};

template <unsigned Offset, DrawCarDeletionTable Table>
__attribute__((no_icf)) void* NFS_THISCALL DeleteDrawCarFromInterface(void* face, unsigned flags) {
    auto* const storage = static_cast<char*>(face) - Offset;
    if constexpr (Table == DrawCarDeletionTable::Standard ||
                  Table == DrawCarDeletionTable::AlternateStandard) {
        return DrawCarRenderService::Delete(storage, flags);
    } else {
        return DrawCarRenderService::DeleteExtendedStorage(storage, flags);
    }
}

// Performance and Race deletion must borrow the original flags slot.
// Adjust only ECX and tail-jump with the caller's stack untouched.
template <unsigned Offset, auto Delete>
__attribute__((naked, noipa)) void* NFS_THISCALL DeleteDrawCarWithBorrowedFlags(void*, unsigned) {
    asm volatile("subl %[offset], %%ecx\n\tjmp %P[target]"
        : : [offset] "i"(Offset), [target] "i"(Delete) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00693af0, nfs::car::IsDrawCarHidden);
NFS_DIAGNOSTIC_CODE(0x00693af0, nfs::car::IsDrawCarHidden);
NFS_BIND_CODE(0x00693b20, nfs::car::DrawCarRenderService::HideModel);
NFS_DIAGNOSTIC_CODE(0x00693b20, nfs::car::DrawCarRenderService::HideModel);
NFS_BIND_CODE(0x00693b40, nfs::car::ReleaseDrawCarService);
NFS_DIAGNOSTIC_CODE(0x00693b40, nfs::car::ReleaseDrawCarService);
NFS_BIND_CODE(0x00693b70, nfs::car::HandleDrawCarService);
NFS_DIAGNOSTIC_CODE(0x00693b70, nfs::car::HandleDrawCarService);
NFS_BIND_CODE(0x006b6f80, nfs::car::IsDrawCarPartVisible);
NFS_DIAGNOSTIC_CODE(0x006b6f80, nfs::car::IsDrawCarPartVisible);
NFS_BIND_CODE(0x006b6fb0, nfs::car::FillDrawCarServicePacket);
NFS_DIAGNOSTIC_CODE(0x006b6fb0, nfs::car::FillDrawCarServicePacket);
NFS_BIND_CODE(0x006ba250, nfs::car::ReleaseDrawCarChildModels);
NFS_DIAGNOSTIC_CODE(0x006ba250, nfs::car::ReleaseDrawCarChildModels);
NFS_BIND_CODE(0x006bb540, nfs::car::ShowDrawCarPart);
NFS_DIAGNOSTIC_CODE(0x006bb540, nfs::car::ShowDrawCarPart);
NFS_BIND_CODE(0x006bb9f0, nfs::car::HideDrawCarPart);
NFS_DIAGNOSTIC_CODE(0x006bb9f0, nfs::car::HideDrawCarPart);

NFS_BIND_CODE(0x006bbc20, nfs::car::DeleteDrawCarFromInterface<0x08u, nfs::car::DrawCarDeletionTable::Standard>);
NFS_DIAGNOSTIC_CODE(0x006bbc20, nfs::car::DeleteDrawCarFromInterface<0x08u, nfs::car::DrawCarDeletionTable::Standard>);
NFS_BIND_CODE(0x006bbc30, nfs::car::DeleteDrawCarFromInterface<0x4cu, nfs::car::DrawCarDeletionTable::Standard>);
NFS_DIAGNOSTIC_CODE(0x006bbc30, nfs::car::DeleteDrawCarFromInterface<0x4cu, nfs::car::DrawCarDeletionTable::Standard>);
NFS_BIND_CODE(0x006bbc40, nfs::car::DeleteDrawCarFromInterface<0x54u, nfs::car::DrawCarDeletionTable::Standard>);
NFS_DIAGNOSTIC_CODE(0x006bbc40, nfs::car::DeleteDrawCarFromInterface<0x54u, nfs::car::DrawCarDeletionTable::Standard>);
NFS_BIND_CODE(0x006bbc50, nfs::car::DeleteDrawCarFromInterface<0x60u, nfs::car::DrawCarDeletionTable::Standard>);
NFS_DIAGNOSTIC_CODE(0x006bbc50, nfs::car::DeleteDrawCarFromInterface<0x60u, nfs::car::DrawCarDeletionTable::Standard>);
NFS_BIND_CODE(0x006bbeb0, nfs::car::DeleteDrawCarFromInterface<0x08u, nfs::car::DrawCarDeletionTable::AlternateStandard>);
NFS_DIAGNOSTIC_CODE(0x006bbeb0, nfs::car::DeleteDrawCarFromInterface<0x08u, nfs::car::DrawCarDeletionTable::AlternateStandard>);
NFS_BIND_CODE(0x006bbec0, nfs::car::DeleteDrawCarFromInterface<0x4cu, nfs::car::DrawCarDeletionTable::AlternateStandard>);
NFS_DIAGNOSTIC_CODE(0x006bbec0, nfs::car::DeleteDrawCarFromInterface<0x4cu, nfs::car::DrawCarDeletionTable::AlternateStandard>);
NFS_BIND_CODE(0x006bbed0, nfs::car::DeleteDrawCarFromInterface<0x54u, nfs::car::DrawCarDeletionTable::AlternateStandard>);
NFS_DIAGNOSTIC_CODE(0x006bbed0, nfs::car::DeleteDrawCarFromInterface<0x54u, nfs::car::DrawCarDeletionTable::AlternateStandard>);
NFS_BIND_CODE(0x006bbee0, nfs::car::DeleteDrawCarFromInterface<0x60u, nfs::car::DrawCarDeletionTable::AlternateStandard>);
NFS_DIAGNOSTIC_CODE(0x006bbee0, nfs::car::DeleteDrawCarFromInterface<0x60u, nfs::car::DrawCarDeletionTable::AlternateStandard>);
NFS_BIND_CODE(0x006bbfd0, nfs::car::DeleteDrawCarWithBorrowedFlags<0x08u, &nfs::car::DrawCarRenderService::DeletePerformance>);
NFS_DIAGNOSTIC_CODE(0x006bbfd0, nfs::car::DeleteDrawCarWithBorrowedFlags<0x08u, &nfs::car::DrawCarRenderService::DeletePerformance>);
NFS_BIND_CODE(0x006bbfe0, nfs::car::DeleteDrawCarWithBorrowedFlags<0x4cu, &nfs::car::DrawCarRenderService::DeletePerformance>);
NFS_DIAGNOSTIC_CODE(0x006bbfe0, nfs::car::DeleteDrawCarWithBorrowedFlags<0x4cu, &nfs::car::DrawCarRenderService::DeletePerformance>);
NFS_BIND_CODE(0x006bbff0, nfs::car::DeleteDrawCarWithBorrowedFlags<0x54u, &nfs::car::DrawCarRenderService::DeletePerformance>);
NFS_DIAGNOSTIC_CODE(0x006bbff0, nfs::car::DeleteDrawCarWithBorrowedFlags<0x54u, &nfs::car::DrawCarRenderService::DeletePerformance>);
NFS_BIND_CODE(0x006bc000, nfs::car::DeleteDrawCarWithBorrowedFlags<0x60u, &nfs::car::DrawCarRenderService::DeletePerformance>);
NFS_DIAGNOSTIC_CODE(0x006bc000, nfs::car::DeleteDrawCarWithBorrowedFlags<0x60u, &nfs::car::DrawCarRenderService::DeletePerformance>);
NFS_BIND_CODE(0x006bc080, nfs::car::DeleteDrawCarFromInterface<0x08u, nfs::car::DrawCarDeletionTable::Extended>);
NFS_DIAGNOSTIC_CODE(0x006bc080, nfs::car::DeleteDrawCarFromInterface<0x08u, nfs::car::DrawCarDeletionTable::Extended>);
NFS_BIND_CODE(0x006bc090, nfs::car::DeleteDrawCarFromInterface<0x4cu, nfs::car::DrawCarDeletionTable::Extended>);
NFS_DIAGNOSTIC_CODE(0x006bc090, nfs::car::DeleteDrawCarFromInterface<0x4cu, nfs::car::DrawCarDeletionTable::Extended>);
NFS_BIND_CODE(0x006bc0a0, nfs::car::DeleteDrawCarFromInterface<0x54u, nfs::car::DrawCarDeletionTable::Extended>);
NFS_DIAGNOSTIC_CODE(0x006bc0a0, nfs::car::DeleteDrawCarFromInterface<0x54u, nfs::car::DrawCarDeletionTable::Extended>);
NFS_BIND_CODE(0x006bc0b0, nfs::car::DeleteDrawCarFromInterface<0x60u, nfs::car::DrawCarDeletionTable::Extended>);
NFS_DIAGNOSTIC_CODE(0x006bc0b0, nfs::car::DeleteDrawCarFromInterface<0x60u, nfs::car::DrawCarDeletionTable::Extended>);
NFS_BIND_CODE(0x006bc140, nfs::car::DeleteDrawCarFromInterface<0x08u, nfs::car::DrawCarDeletionTable::AlternateExtended>);
NFS_DIAGNOSTIC_CODE(0x006bc140, nfs::car::DeleteDrawCarFromInterface<0x08u, nfs::car::DrawCarDeletionTable::AlternateExtended>);
NFS_BIND_CODE(0x006bc150, nfs::car::DeleteDrawCarFromInterface<0x4cu, nfs::car::DrawCarDeletionTable::AlternateExtended>);
NFS_DIAGNOSTIC_CODE(0x006bc150, nfs::car::DeleteDrawCarFromInterface<0x4cu, nfs::car::DrawCarDeletionTable::AlternateExtended>);
NFS_BIND_CODE(0x006bc160, nfs::car::DeleteDrawCarFromInterface<0x54u, nfs::car::DrawCarDeletionTable::AlternateExtended>);
NFS_DIAGNOSTIC_CODE(0x006bc160, nfs::car::DeleteDrawCarFromInterface<0x54u, nfs::car::DrawCarDeletionTable::AlternateExtended>);
NFS_BIND_CODE(0x006bc170, nfs::car::DeleteDrawCarFromInterface<0x60u, nfs::car::DrawCarDeletionTable::AlternateExtended>);
NFS_DIAGNOSTIC_CODE(0x006bc170, nfs::car::DeleteDrawCarFromInterface<0x60u, nfs::car::DrawCarDeletionTable::AlternateExtended>);
NFS_BIND_CODE(0x006bc250, nfs::car::DeleteDrawCarWithBorrowedFlags<0x08u, &nfs::car::DrawCarRenderService::DeleteRace>);
NFS_DIAGNOSTIC_CODE(0x006bc250, nfs::car::DeleteDrawCarWithBorrowedFlags<0x08u, &nfs::car::DrawCarRenderService::DeleteRace>);
NFS_BIND_CODE(0x006bc260, nfs::car::DeleteDrawCarWithBorrowedFlags<0x4cu, &nfs::car::DrawCarRenderService::DeleteRace>);
NFS_DIAGNOSTIC_CODE(0x006bc260, nfs::car::DeleteDrawCarWithBorrowedFlags<0x4cu, &nfs::car::DrawCarRenderService::DeleteRace>);
NFS_BIND_CODE(0x006bc270, nfs::car::DeleteDrawCarWithBorrowedFlags<0x54u, &nfs::car::DrawCarRenderService::DeleteRace>);
NFS_DIAGNOSTIC_CODE(0x006bc270, nfs::car::DeleteDrawCarWithBorrowedFlags<0x54u, &nfs::car::DrawCarRenderService::DeleteRace>);
NFS_BIND_CODE(0x006bc280, nfs::car::DeleteDrawCarWithBorrowedFlags<0x60u, &nfs::car::DrawCarRenderService::DeleteRace>);
NFS_DIAGNOSTIC_CODE(0x006bc280, nfs::car::DeleteDrawCarWithBorrowedFlags<0x60u, &nfs::car::DrawCarRenderService::DeleteRace>);
NFS_BIND_CODE(0x006bbba0, nfs::car::ReadVisibility);
NFS_DIAGNOSTIC_CODE(0x006bbba0, nfs::car::ReadVisibility);
NFS_BIND_CODE(0x006bbbd0, nfs::car::ReadDistanceToView);
NFS_DIAGNOSTIC_CODE(0x006bbbd0, nfs::car::ReadDistanceToView);
