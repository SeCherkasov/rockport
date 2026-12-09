#include "game/frontend/garage/shopping_cart_numeric.h"
#include "game/frontend/garage/garage_widget_numeric.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include <bit>
#include "core/hook.h"
namespace nfs::frontend {
namespace {
template<class Real> float Subtract(float loaded, float memory) {
 auto result=math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(loaded)-math::Calculation(memory)));
#if defined(__x86_64__)
 if(std::isnan(loaded)&&std::isnan(memory)) result=std::bit_cast<float>(math::SelectLoadedFloatNaN(std::bit_cast<unsigned>(loaded),std::bit_cast<unsigned>(memory),std::bit_cast<unsigned>(result)));
#endif
 return result;
}
}

bool ShoppingCartNumeric::PricesVisible() const { return (careerFlags & 1u) || allowHeat; }
void ShoppingCartNumeric::Refresh() {
    const unsigned key = pending->enabled ? 0x696ae039u : 0xe719881cu;
    publication.Texture(image, key);
    publication.Caption(*this);
    if (pending->counter && PricesVisible() && !backRoom) {
        const auto* const counter = pending->counter;
        publication.Integer(amount, GarageTradeInPrice(counter ? &counter->score : nullptr));
    } else publication.Empty(amount);
    if (PricesVisible() && !backRoom) {
        const int number = pending->price->score;
        publication.Integer(data, number);
    } else publication.Empty(data);
}
void ShoppingCartNumeric::Layout() {
    math::WithPrecision([&]<class Real>() {
        const auto round = [](math::Calculation v) { return math::StoreCalculation32(math::RoundCalculation<Real>(v)); };
        const math::Calculation imageY = y;
        const float imageX = x;
        const auto offset = math::RoundCalculation<Real>(imageY - 4);
        PlaceElementOrigin(image, imageX, math::StoreCalculation32(offset));
        const math::Calculation nameX = x;
        const float nameY = y;
        const auto nameOffset = math::RoundCalculation<Real>(nameX + 36);
        PlaceElementOrigin(name, math::StoreCalculation32(nameOffset), nameY);
        // 7A5CC4..7A5D6D reuse three private value slots. In particular the
        // second Origin's X aliases the held data-column value, not the
        // first Origin's X. Kind 5 and missing-font refusals expose this.
        float first, second, third;
        auto* object = amount;
        first = y;
        ElementOrigin(object, &second, &third);
        PlaceElementOrigin(object, second, first);
        object = amount;
        first = dataX;
        ElementFarCorner(object, &third, &second);
        PostElementRecord(object, round(math::Calculation(first) + 16), second);
        object = data;
        second = y;
        ElementOrigin(object, &first, &third);
        PlaceElementOrigin(object, first, second);
        object = data;
        first = dataX;
        ElementFarCorner(object, &third, &second);
        // 008B7334 is the algorithm's readonly column offset, 0x42d00000.
        PostElementRecord(object, round(math::Calculation(first) + 104), second);
        auto* const mark = backing;
        if (mark) {
            const float markY = Subtract<Real>(y, backingOffsetY);
            const float markX = Subtract<Real>(x, backingOffsetX);
            PlaceElementOrigin(mark, markX, markY);
        }
    });
}
#if defined(__x86_64__)
namespace {
void LayoutShoppingCart(ShoppingCartNumeric* row) { row->Layout(); }
void RefreshShoppingCart(ShoppingCartNumeric* row) { row->Refresh(); }
}
NFS_BIND_CODE(0x007a5c80, LayoutShoppingCart);
NFS_BIND_CODE(0x007bb150, RefreshShoppingCart);
#endif
} // namespace nfs::frontend
