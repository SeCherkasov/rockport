#include "game/frontend/garage/state_storage.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/customize_screen.h"

#include <bit>
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using IsBound = unsigned char NFS_THISCALL(void*, unsigned, int);
using Accept = unsigned char NFS_THISCALL(void*, unsigned);

template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& At(void* base, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(base) + offset);
}
void* Garage() { return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)); }

struct OptionConstruction {
    CustomizeScreen* screen;
    void* database;
    const unsigned& dataArgument;
    const unsigned& nameArgument;
    const unsigned& helpArgument;
    unsigned& actionArgument;
    unsigned action;
    int result = -1;
    volatile bool armed = false;
};
void ReleaseOption(void* payload) {
    auto& state = *static_cast<OptionConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        const unsigned block = static_cast<const volatile unsigned&>(state.actionArgument);
        ::nfs::memory::runtime::Release(reinterpret_cast<void*>(block));
    }
}
void ConstructOption(void* payload) {
    auto& state = *static_cast<OptionConstruction*>(payload);
    auto* const fields = static_cast<volatile CustomizeScreen*>(state.screen);
    if (((At<unsigned char>(state.database, 0x12c) & 1u) != 0 ||
         Global<unsigned char>(NFS_AT(bss_009B9E8D)) != 0) &&
        ::nfs::frontend::customization_mode::IsBackRoom() != 0 &&
        CodeAt<IsBound>(0x007bad10u)(Garage(), state.action, 1) != 0) {
        return;
    }
    auto* const option = static_cast<CustomizeMainOption*>(
        ::nfs::memory::runtime::Allocate(0x58));
    // The native allocation credit uses its fourth physical argument as scratch.
    static_cast<volatile unsigned&>(state.actionArgument) = reinterpret_cast<unsigned>(option);
    state.armed = true;
    if (option != nullptr) {
        const unsigned help = static_cast<const volatile unsigned&>(state.helpArgument);
        const unsigned name = static_cast<const volatile unsigned&>(state.nameArgument);
        const unsigned category = fields->category;
        option->item.Initialize(name, reinterpret_cast<void*>(help), nullptr);
        const unsigned data = static_cast<const volatile unsigned&>(state.dataArgument);
        auto* const row = static_cast<volatile CustomizeMainOption*>(option);
        row->item.table = NFS_AT(rdata_008B7518, 0x40);
        row->data = data;
        row->status = 1;
        row->combinedKey = (category << 16) | state.action;
    }
    state.armed = false;
    state.screen->menu.AppendOption(option);
    if (CodeAt<IsBound>(0x007bad10u)(Garage(), state.action, 0) != 0) {
        static_cast<volatile CustomizeMainOption*>(option)->status = 2;
    } else if (CodeAt<Accept>(0x007a50e0u)(Garage(), state.action) != 0) {
        static_cast<volatile CustomizeMainOption*>(option)->status = 3;
    }
    const unsigned count = static_cast<unsigned>(fields->menu.scroller.itemCount);
    state.result = std::bit_cast<int>(count - 3u);
}
}  // namespace

int CustomizeScreen::AppendOption(unsigned data, unsigned name, unsigned help, unsigned action) {
    return AppendOptionArguments(data, name, help, action);
}
int CustomizeScreen::AppendOptionArguments(const unsigned& data, const unsigned& name,
                                           const unsigned& help, unsigned& actionArgument) {
    void* const database = NFS_OBJ(bss_0091CF90, .field_00);
    const unsigned action = static_cast<const volatile unsigned&>(actionArgument);
    OptionConstruction state{this, database, data, name, help, actionArgument, action};
    platform::RunWithRuntimeCleanup(ConstructOption, ReleaseOption, &state);
    return state.result;
}

CustomizeMainOption* CustomizeMainOption::Initialize(
    unsigned data, unsigned name, unsigned help, unsigned action, unsigned group) {
    return InitializeArguments(data, name, help, action, group);
}
CustomizeMainOption* CustomizeMainOption::InitializeArguments(
    const unsigned& dataArgument, const unsigned& nameArgument, const unsigned& helpArgument,
    const unsigned& actionArgument, const unsigned& groupArgument) {
    const unsigned help = static_cast<const volatile unsigned&>(helpArgument);
    const unsigned name = static_cast<const volatile unsigned&>(nameArgument);
    item.Initialize(name, reinterpret_cast<void*>(help), nullptr);
    const unsigned group = static_cast<const volatile unsigned&>(groupArgument);
    const unsigned action = static_cast<const volatile unsigned&>(actionArgument);
    const unsigned data = static_cast<const volatile unsigned&>(dataArgument);
    auto* const fields = static_cast<volatile CustomizeMainOption*>(this);
    fields->combinedKey = (group << 16) | action;
    fields->item.table = NFS_AT(rdata_008B7518, 0x40);
    fields->data = data;
    fields->status = 1;
    return this;
}
}  // namespace nfs::frontend
