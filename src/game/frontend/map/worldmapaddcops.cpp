#include "core/original_data/shared/camera_support_tables.h"
#include "game/sim/object_index_storage.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/legacy/minimap.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/map/worldmap.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int NFS_THISCALL WorldMap_AddMapItemOption(void* self, unsigned label, unsigned group);
}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep52 {
}  // namespace nfs::sweep52



// The world map's pursuit icons: one item per active cop vehicle (a copter
// gets the helicopter item, a car a numbered MMICON_COPCAR icon), placed at
// the vehicle's map position and heading and linked at the tail of the
// map's item list.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

inline long double Wide(float value) { return value; }

}  // namespace

// Slots +0x88 of the vehicle and +0x8C of its AI: byte answers (`test al`).
using AddCops531060FlagFn = unsigned char NFS_THISCALL(void* self);
// Slot +0x4 of the vehicle: its simable; slot +0x44: its attributes, whose
// first word is the class key.
using AddCops531060ObjectFn = void* NFS_THISCALL(void* self);
// 0x005D59F0 -- IList::Find, thiscall (interface id), ret 4.
using AddCops531060FindFn = void* NFS_THISCALL(void* self, unsigned id);
// 0x00579840 -- cdecl (position[2], direction[2], simable).
// 0x0045DED0 -- bATan, cdecl (y, x) as words, the angle in ax.
using AddCops531060AngleFn = unsigned short(unsigned y, unsigned x);
// 0x00530DF0 -- WorldMap::AddMapItemOption, thiscall (label, group), ret 8.
using AddCops531060OptionFn = int NFS_THISCALL(void* self, unsigned label,
                                               unsigned group);
// 0x00516AF0 -- cFEng::FindPackage, thiscall (name), ret 4.
// 0x005B8550 -- FEPackage::FindObjectByHash, thiscall (hash), ret 4.
// 0x00652AD0 -- operator new, cdecl (size).
// 0x0052F660 -- HeliItem::HeliItem, thiscall, ret 0x14, answers `this`.
using AddCops531060HeliFn = void* NFS_THISCALL(void* self, void* icon,
                                               void* object, float* map,
                                               float* world, float heading);
// 0x0052F500 -- the map item's base constructor, thiscall, ret 0x18.
using AddCops531060ItemFn = void* NFS_THISCALL(void* self, int kind,
                                               void* object, float* map,
                                               float* world, float heading,
                                               int flag);
// 0x00573140 -- FEngHashString, cdecl (format, ...), the hash in eax.
using AddCops531060HashFn = unsigned(const char* format, int number);

// 0x00531060, 741 bytes. WorldMap::AddCops: for every vehicle of the list
// at 0x0092CE9C (count 0x0092CEA4) whose slot +0x88 says yes and whose AI
// (IList::Find 0x004038E0) says yes at +0x8C: its map position from the
// track box at +0x13C and the map transform at +0x144..+0x150, its
// heading from bATan, then a HeliItem (0x40 bytes) when its class key is
// the one at 0x0092C4F4, else a copcar item (0x3C bytes, vtable
// 0x0089D768), linked at the tail of the list at +0x154. A copter adds the
// option 0xEAD9BD85, any car the option 0xEAD6EF6C at the end. The fs:0
// frame only frees the block if a constructor throws. Thiscall, no stack
// words, bare ret.
void NFS_THISCALL AddCops_531060(void* self) {
    auto* const world_map = static_cast<::nfs::frontend::WorldMap*>(self);
    void** cursor = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u)));
    if (cursor == cursor + Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u)))) {
        return;
    }
    int cars = 0;
    do {
        void* const vehicle = *cursor;
        if (Slot<AddCops531060FlagFn>(vehicle, 0x88)(vehicle) == 0) {
            goto next;
        }
        {
            // 0x005310B5..0x00531168: the AI, the position and heading.
            void* const ai = ::nfs::Named<AddCops531060FindFn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(*cursor, 0x4), CodeAddress(0x004038e0u));
            void* const car = *cursor;
            void* const simable =
                Slot<AddCops531060ObjectFn>(car, 0x4)(car);
            float position[2];
            float direction[2];
            ::nfs::frontend::Minimap::ProjectVehicleVectors(
                position, direction, simable);
            unsigned world[2];
            world[1] = At<unsigned>(position, 0x4);
            world[0] = At<unsigned>(position, 0x0);
            void* const track = At<void*>(self, 0x13c);
            volatile float map[2];
            map[0] = (Wide(position[0]) - At<float>(track, 0xac)) /
                     At<float>(track, 0xb4);
            const long double down =
                (Wide(At<float>(track, 0xb0)) - position[1]) /
                    At<float>(track, 0xb4) +
                Constant(NFS_AT(sharedUnitAndBaseInterface));
            map[0] = Wide(map[0]) * world_map->field_14c +
                     world_map->field_144;
            map[1] = down * world_map->field_150 + world_map->field_148;
            const unsigned short turn =
                ::nfs::CodeAt<AddCops531060AngleFn>(0x0045ded0u)(
                    At<unsigned>(direction, 0x4),
                    At<unsigned>(direction, 0x0));
            volatile float heading =
                static_cast<long double>(static_cast<int>(turn)) *
                Constant(NFS_AT(packedAngleDegreesPerUnit));
            if (ai == nullptr) {
                goto next;
            }
            if (Slot<AddCops531060FlagFn>(ai, 0x8c)(ai) == 0) {
                goto next;
            }

            float* const mapPoint = const_cast<float*>(map);
            float* const worldPoint = reinterpret_cast<float*>(world);
            void* item;
            void* const attributes =
                Slot<AddCops531060ObjectFn>(*cursor, 0x44)(*cursor);
            if (At<unsigned>(attributes, 0x0) ==
                ::nfs::car::HelicopterVehicleKind()) {
                // 0x0053119A..0x00531245: the copter.
                ::nfs::Named<AddCops531060OptionFn>(&::nfs::frontend::WorldMap_AddMapItemOption)(
                    self, 0xead9bd85u, 8);
                void* shadow = nullptr;
                if (At<void*>(self, 0x10) != nullptr) {
                    void* const package =
                        ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(At<void*>(self, 0x10)));
                    if (package != nullptr) {
                        void* const found = static_cast<FEPackage*>(package)->FindObjectByHash(0xe26be422u);
                        if (found != nullptr) {
                            shadow = found;
                        }
                    }
                }
                void* icon = nullptr;
                if (At<void*>(self, 0x10) != nullptr) {
                    void* const package =
                        ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(At<void*>(self, 0x10)));
                    if (package != nullptr) {
                        void* const found = static_cast<FEPackage*>(package)->FindObjectByHash(0x21390e47u);
                        if (found != nullptr && At<int>(found, 0x18) == 1) {
                            icon = found;
                        }
                    }
                }
                void* const block =
                    ::nfs::memory::runtime::Allocate(0x40);
                item = nullptr;
                if (block != nullptr) {
                    item = ::nfs::CodeAt<AddCops531060HeliFn>(0x0052f660u)(
                        block, icon, shadow, mapPoint, worldPoint, heading);
                }
            } else {
                // 0x0053124A..0x005312D8: a numbered car.
                void* const name = At<void*>(self, 0x10);
                const unsigned hash =
                    ::nfs::CodeAt<AddCops531060HashFn>(0x00573140u)(
                        ImageText(NFS_AT(rdata_0089D924)), cars);
                void* icon = nullptr;
                if (name != nullptr) {
                    void* const package =
                        ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(name));
                    if (package != nullptr) {
                        void* const found = static_cast<FEPackage*>(package)->FindObjectByHash(hash);
                        if (found != nullptr && At<int>(found, 0x18) == 1) {
                            icon = found;
                        }
                    }
                }
                ++cars;
                void* const block =
                    ::nfs::memory::runtime::Allocate(0x3c);
                item = nullptr;
                if (block != nullptr) {
                    ::nfs::CodeAt<AddCops531060ItemFn>(0x0052f500u)(
                        block, 4, icon, mapPoint, worldPoint, heading, 0);
                    At<unsigned>(block, 0x0) = NFS_AT(rdata_0089D768);
                    At<int>(block, 0x38) = -1;
                    item = block;
                }
            }

            // 0x005312DA..0x00531305: link at the tail.
            unsigned char* const node =
                item != nullptr ? static_cast<unsigned char*>(item) + 4
                                : nullptr;
            void* const tail = At<void*>(self, 0x158);
            void* const head = static_cast<unsigned char*>(self) + 0x154;
            At<void*>(tail, 0x0) = node;
            At<void*>(head, 0x4) = node;
            At<void*>(node, 0x4) = tail;
            At<void*>(node, 0x0) = head;
        }
    next:
        ++cursor;
    } while (cursor != Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u))) +
                           Global<int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u))));

    if (cars > 0) {
        ::nfs::Named<AddCops531060OptionFn>(&::nfs::frontend::WorldMap_AddMapItemOption)(self, 0xead6ef6cu,
                                                          4);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00531060, nfs::frontend::AddCops_531060);
NFS_DIAGNOSTIC_CODE(0x00531060, nfs::frontend::AddCops_531060);
