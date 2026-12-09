#include "game/car/powertrain/powertrain_rating_services.h"
#if defined(__i386__)
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/instances/default_value.h"
#include "game/car/powertrain/racer_engine_construction_interfaces.h"
namespace nfs::attrib {
struct Copy_68a6d0;
struct Bind_4ab2c0;
struct Bind_66b970;
struct Bind_68b0f0;
template<class T> CollectionHandle* NFS_THISCALL HandleBindCopy(CollectionHandle*, const CollectionHandle*);
template<class T> CollectionHandle* NFS_THISCALL HandleBind(CollectionHandle*, void*, unsigned, void*);
}
namespace nfs::car {
namespace {
static_assert(sizeof(PowertrainCollection) == sizeof(attrib::CollectionHandle));
static_assert(offsetof(PowertrainCollection, base) == offsetof(attrib::CollectionHandle, base));
attrib::CollectionHandle* Handle(PowertrainCollection* source) {
    return reinterpret_cast<attrib::CollectionHandle*>(source);
}
void Copy(void*, void* owner, PowertrainCollection* output) {
    auto* source = static_cast<RacerConstructionOwner*>(owner)->VehicleCollection();
    attrib::HandleBindCopy<attrib::Copy_68a6d0>(Handle(output), source);
}
void Open(void*, const PowertrainCollection* vehicle, unsigned key, PowertrainCollection* output) {
    auto* value = attrib::GetValuePtr(const_cast<PowertrainCollection*>(vehicle), key, 0);
    if (!value) value = attrib::DefaultValuePtr(0xc);
    if (key == 0xf1f5fbc7u) attrib::HandleBind<attrib::Bind_4ab2c0>(Handle(output), value, 0, nullptr);
    else attrib::HandleBind<attrib::Bind_66b970>(Handle(output), value, 0, nullptr);
}
void Default(void*, PowertrainCollection* output) {
    attrib::HandleBind<attrib::Bind_68b0f0>(Handle(output), nullptr, 0, nullptr);
}
void Release(void*, PowertrainCollection* output) { Handle(output)->Release(); }
}
PowertrainRatingServices OriginalPowertrainRatingServices() { return {nullptr, Copy, Open, Default, Release}; }
}
#endif
