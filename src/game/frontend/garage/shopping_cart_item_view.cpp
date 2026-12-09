#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/garage/feshoppingcartitem.h"

#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::frontend {
void ClearSubtree(void*);
void MarkSubtree(void*);
void SelectEntryByKey(void*, const void*, char);
void PlaceElementOrigin_524cc0(void*, float, float);
void ElementOrigin_514fd0(void*, float*, float*);
void ElementFarCorner_515140(void*, float*, float*);
void PostRecordAt_524e20(void*, float, float);
void SetField24_515b90(void*, unsigned);
}
namespace nfs::frontend {
namespace {
template <class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float Rounded(long double value) {
    volatile float result = static_cast<float>(value);
    return result;
}
bool PricesVisible() {
    void* const settings = *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0091CF90));
    return (At<unsigned char>(settings, 0x12c) & 1u) != 0 ||
        *reinterpret_cast<const volatile unsigned char*>(NFS_AT(bss_009B9E8D)) != 0;
}
using Move = void(void*, float, float);
using Read = void(void*, float*, float*);
using Post = int(void*, const char*, ...);
using Word = unsigned __attribute__((may_alias));
unsigned Bits(const volatile float& value) {
    return *reinterpret_cast<const volatile Word*>(&value);
}
void MoveWords(Move* move, void* object, unsigned x, unsigned y) {
    // These cdecl float arguments are stack words. MOV/push in 7A5C80
    // preserves signalling NaNs; passing through x87 would quiet them.
    std::bit_cast<void(*)(void*, unsigned, unsigned)>(move)(object, x, y);
}
}

void FEShoppingCartItem::Show() {
    menuItem.Show();
    auto* const fields = static_cast<volatile FEShoppingCartItem*>(this);
    ClearSubtree(fields->amount);
    ClearSubtree(fields->image);
}

void FEShoppingCartItem::Hide() {
    menuItem.Hide();
    auto* const fields = static_cast<volatile FEShoppingCartItem*>(this);
    MarkSubtree(fields->amount);
    MarkSubtree(fields->image);
}

void FEShoppingCartItem::Layout() {
    auto* const fields = static_cast<volatile FEShoppingCartItem*>(this);
    const long double imageY = fields->y;
    const unsigned imageX = Bits(fields->x);
    const long double imageOffset = imageY - Constant(NFS_AT(earlySharedFloatFour));
    void* const currentImage = fields->image;
    MoveWords(Named<Move>(&PlaceElementOrigin_524cc0), currentImage, imageX,
        std::bit_cast<unsigned>(Rounded(imageOffset)));

    const long double nameX = fields->x;
    const unsigned nameY = Bits(fields->y);
    const long double nameOffset = nameX + Constant(NFS_AT(sharedFloat36));
    void* const currentName = fields->name;
    MoveWords(Named<Move>(&PlaceElementOrigin_524cc0), currentName,
        std::bit_cast<unsigned>(Rounded(nameOffset)), nameY);

    // 7A5CC4..7A5D6D reuse three value slots. The data Origin's X
    // shares the held column value, exposed by kind-5/no-font refusals.
    unsigned first, second, third;
    void* object = fields->amount;
    first = Bits(fields->y);
    Named<Read>(&ElementOrigin_514fd0)(object, reinterpret_cast<float*>(&second), reinterpret_cast<float*>(&third));
    MoveWords(Named<Move>(&PlaceElementOrigin_524cc0), object, second, first);
    object = fields->amount;
    first = Bits(fields->dataX);
    Named<Read>(&ElementFarCorner_515140)(object, reinterpret_cast<float*>(&third), reinterpret_cast<float*>(&second));
    MoveWords(Named<Move>(&PostRecordAt_524e20), object,
        std::bit_cast<unsigned>(Rounded(static_cast<long double>(std::bit_cast<float>(first)) + Constant(NFS_AT(sharedFloat16)))), second);
    object = fields->data;
    second = Bits(fields->y);
    Named<Read>(&ElementOrigin_514fd0)(object, reinterpret_cast<float*>(&first), reinterpret_cast<float*>(&third));
    MoveWords(Named<Move>(&PlaceElementOrigin_524cc0), object, first, second);
    object = fields->data;
    first = Bits(fields->dataX);
    Named<Read>(&ElementFarCorner_515140)(object, reinterpret_cast<float*>(&third), reinterpret_cast<float*>(&second));
    MoveWords(Named<Move>(&PostRecordAt_524e20), object,
        std::bit_cast<unsigned>(Rounded(static_cast<long double>(std::bit_cast<float>(first)) + Constant(NFS_AT(rdata_008B7334)))), second);

    void* const mark = fields->backing;
    if (mark != nullptr) {
        const float markY = Rounded(static_cast<long double>(fields->y) - fields->backingOffsetY);
        const float markX = Rounded(static_cast<long double>(fields->x) - fields->backingOffsetX);
        Named<Move>(&PlaceElementOrigin_524cc0)(mark, markX, markY);
    }
}

void FEShoppingCartItem::SetFocus(unsigned token) {
    auto* const fields = static_cast<volatile FEShoppingCartItem*>(this);
    void* const label = fields->name;
    const unsigned labelKey = At<unsigned>(label, 0x10);
    CodeAt<void(unsigned, unsigned)>(0x00515e90u)(token, labelKey);
    SelectEntryByKey(fields->name, reinterpret_cast<const void*>(0x249db7b7u), 1);
    SelectEntryByKey(fields->data, reinterpret_cast<const void*>(0x249db7b7u), 1);
    SelectEntryByKey(fields->amount, reinterpret_cast<const void*>(0x249db7b7u), 1);
    void* const extra = fields->backing;
    if (extra != nullptr) {
        ClearSubtree(extra);
        SelectEntryByKey(fields->backing, reinterpret_cast<const void*>(0x249db7b7u), 1);
    }
}

void FEShoppingCartItem::RemoveFocus() {
    auto* const fields = static_cast<volatile FEShoppingCartItem*>(this);
    const unsigned key = At<unsigned char>(fields->pendingPart, 0x14) != 0
        ? 0x7ab5521au : 0x00163c76u;
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(fields->name), key, 1);
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(fields->data), key, 1);
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(fields->amount), key, 1);
    void* const extra = fields->backing;
    if (extra != nullptr) {
        MarkSubtree(extra);
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(fields->backing), 0x7ab5521au, 1);
    }
}

void FEShoppingCartItem::Refresh() {
    auto* const fields = static_cast<volatile FEShoppingCartItem*>(this);
    const unsigned key = At<unsigned char>(fields->pendingPart, 0x14) != 0
        ? 0x696ae039u : 0xe719881cu;
    Named<void(void*, unsigned)>(&SetField24_515b90)(fields->image, key);
    RefreshCaption();

    const char* const format = reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14));
    const char* const empty = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    if (At<void*>(fields->pendingPart, 0x10) != nullptr && PricesVisible() &&
        ::nfs::frontend::customization_mode::IsBackRoom() == 0) {
        void* const counter = At<void*>(fields->pendingPart, 0x10);
        int number = 0;
        if (counter != nullptr) {
            const long double value = static_cast<long double>(At<int>(counter, 0x24)) *
                Constant(NFS_AT(rdata_0089F71C));
            number = static_cast<int>(static_cast<long long>(value));
        }
        ::nfs::frontend::FEString::Format(fields->amount, format, number);
    } else {
        ::nfs::frontend::FEString::Format(fields->amount, empty);
    }
    if (PricesVisible() && ::nfs::frontend::customization_mode::IsBackRoom() == 0) {
        const int number = At<int>(At<void*>(fields->pendingPart, 0xc), 0x24);
        ::nfs::frontend::FEString::Format(fields->data, format, number);
    } else {
        ::nfs::frontend::FEString::Format(fields->data, empty);
    }
}

}  // namespace nfs::frontend
