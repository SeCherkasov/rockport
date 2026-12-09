#include "game/frontend/garage/garage_widget_numeric.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"

namespace nfs::frontend {
int GarageTradeInPrice(const volatile int* score) {
    if (!score) return 0;
    return math::WithPrecision([&]<class Real>() {
        // 0089F71C is the algorithm's readonly trade-in fraction, 0x3e800000.
        return math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(*score, 0.25f));
    });
}
void CustomizeHeatScreen::Refresh() {
    publication.Begin(screen);
    if (!(rating.runtime.CareerFlags() & 1u) && !rating.runtime.AllowHeat()) {
        publication.Hide(screen, meter.indicatorObject);
        return;
    }
    math::Calculation value = rating.Actual();
    const float low = meter.minimum;
    if (!(value > low)) value = low;
    const float high = meter.maximum;
    if (!(value < high)) value = high;
    meter.value = math::StoreCalculation32(value);
    math::Calculation rate = rating.Current();
    const float rateLow = meter.minimum;
    const unsigned previous = meter.targetWord;
    volatile bool aboveLow = rate > rateLow;
    meter.previousTargetWord = previous;
    if (!aboveLow) rate = rateLow;
    const float rateHigh = meter.maximum;
    if (!(rate < rateHigh)) rate = rateHigh;
    meter.target = math::StoreCalculation32(rate);
    meter.Refresh();
    publication.Finish(screen);
}
void CustomizeHeatScreen::Bind(const char* package) {
    // 7BB3E0 stores both physical ST0 replies before the widget sees them.
    const float value = math::StoreCalculation32(rating.Actual());
    const float rate = math::StoreCalculation32(rating.Current());
    meter.Bind(package, 1.0f, 5.0f, value, rate);
}
#if defined(__x86_64__)
namespace {
void RefreshCustomizeHeat(CustomizeHeatScreen* screen) { screen->Refresh(); }
int ReadTradeIn(GarageTradeInNode* part) { return GarageTradeInPrice(part->score); }
}
NFS_BIND_CODE(0x007b0e00, RefreshCustomizeHeat);
NFS_BIND_CODE(0x007a2b50, ReadTradeIn);
#endif
} // namespace nfs::frontend
