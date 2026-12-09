#include "game/frontend/garage/selection_numeric.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstring>
#include <cstdio>
#include "game/string/string.h"

namespace nfs::frontend {
namespace {
int CeilingFromInteger(int value) {
    if (value > 9500) return 10000;
    if (value > 8500) return 9000;
    return value <= 7500 ? 7000 : 8000;
}
}
void SelectionPartsScreen::Rebuild() {
    services.RefreshMenu();
    details.RefreshLabel();
    const unsigned count = services.Count();
    if (count - windowCount == 0) return;
    int cost = 0;
    if (((profileFlags & 1u) != 0 || forceCost != 0) && services.BackRoom() == 0) {
        SelectionPart* const current = services.Current();
        if (current != nullptr && services.HasInstalled(current)) {
            void* const installed = services.Installed(current->key);
            int raw = 0;
            if (installed != nullptr) {
                const unsigned key = current->key;
                const int mode = services.Mode();
                raw = services.Cost(mode, key, installed);
            }
            const float scale = costScale;
            cost = math::WithPrecision([&]<class Real>() {
                return math::IntegerConversion::ToInt32(math::IntegerFloatProduct<Real>(raw, scale));
            });
        }
    }
    const unsigned kind = category;
    SelectionPart* const current = services.Current();
    details.Update(current != nullptr ? current->heatRecord : nullptr, std::bit_cast<int>(kind), cost);
    unsigned index = 0;
    SelectionPartsRow* const entry = selected;
    if (entry != nullptr) index = services.Index(entry);
    const unsigned style = selected->option;
    const unsigned freshCount = services.Count();
    const unsigned entries = freshCount - windowCount;
    SelectionPart* const fresh = services.Current();
    details.PublishRecordState(fresh != nullptr ? fresh->heatRecord : nullptr, style, index, entries);
}
void SelectionPartsScreen::HandlePreviewTick() {
    if (closePending == 0) return;
    const unsigned now = clock.now;
    const unsigned then = closeTick;
    const auto elapsed = SelectionElapsed(now, then, clock.secondsPerTick);
    if (!(elapsed > clock.previewDelay)) return;
    closePending = 0;
    services.RefreshSelection();
}
void SelectionPartsScreen::HandleTimingMessage(unsigned message, void* const& first,
    void* const& second, void* const& third) {
    if (message == 0x35f8620bu) {
        details.heldStateEnabled = 1;
        services.RefreshSelection();
    } else if (message == 0x9120409eu || message == 0xb5971bf1u) {
        closeTick = clock.now;
    }
    void* const heldThird = static_cast<void* const volatile&>(third);
    void* const heldSecond = static_cast<void* const volatile&>(second);
    void* const heldFirst = static_cast<void* const volatile&>(first);
    services.BaseMessage(message, heldFirst, heldSecond, heldThird);
    if (message == 0xc98356bau) HandlePreviewTick();
}
void SelectionPaintScreen::PublishPreviewWhenDue() {
    const unsigned then = parts.closeTick;
    const auto elapsed = parts.clock.Elapsed(then);
    if (elapsed > parts.clock.previewDelay) {
        SelectionPart* const current = services.Current();
        void* const record = current->object;
        const unsigned slot = services.Slot();
        services.PublishPart(slot, record);
    } else parts.closePending = 1;
}
void SelectionPaintScreen::RefreshHeader() {
    parts.Rebuild();
    services.PublishTitle();
    PublishPreviewWhenDue();
}
void SelectionGarageScreen::UpdateCarPreview() {
    if (services.PreviewReady() && readyPending != 0) {
        services.QueueReady();
        readyPending = 0;
    }
    const unsigned first = selectionTick;
    if (first == 0 || first == 0x7fffffffu) return;
    const auto elapsed = clock.Elapsed(selectionTick);
    if (!(elapsed >= clock.quarter)) return;
    services.InitializeRide();
    const int heldPlayer = player;
    const unsigned handle = selected->handle;
    services.Preview(handle, heldPlayer);
    selectionTick = 0;
}
void SelectionGarageScreen::AcceptCar(unsigned controller) {
    SelectionGarageRow* const entry = selected;
    if (entry == nullptr || entry->blocked != 0) return;
    const auto elapsed = clock.Elapsed(selectionTick);
    if (elapsed < clock.quarter) return;
    services.Accept(controller);
}
void SelectionRideScreen::PreviewSelectedRide() {
    const int first = previewTick;
    if (first == 0 || first == 0x7fffffff) return;
    const unsigned now = clock.now;
    const unsigned then = static_cast<unsigned>(previewTick);
    const auto elapsed = SelectionElapsed(now, then, clock.secondsPerTick);
    if (!(elapsed >= clock.quarter)) return;
    if (previewRecord == nullptr) return;
    services.InitializeRide();
    void* const record = previewRecord;
    services.BuildAndShow(record);
    previewTick = 0;
}
void SelectionHudScreen::Refresh() {
    parts.Rebuild();
    const unsigned count = parts.services.Count();
    if (count == parts.windowCount) {
        services.HideEmpty();
        return;
    }
    SelectionPart* const entry = parts.services.Current();
    services.PublishOptionalLabel(entry);
    if (parts.category == 0x307u) {
        services.RefreshTachometer();
        services.RefreshColors();
    } else {
        const unsigned now = parts.clock.now;
        const unsigned then = parts.closeTick;
        const auto elapsed = SelectionElapsed(now, then, parts.clock.secondsPerTick);
        if (elapsed > parts.clock.previewDelay)
            services.PublishPart(entry->key, entry->object);
        else parts.closePending = 1;
    }
    services.PublishTitle(entry);
}
void SelectionHudScreen::PublishTachometerCeiling(math::Calculation redline) {
    const int value = math::IntegerConversion::ToInt32(redline);
    tachometerCeiling = value;
    tachometerCeiling = CeilingFromInteger(value);
}
math::Calculation ReadSelectionRedline(const car::PowertrainCollection& vehicle,
                                      const car::PowertrainRatingServices& services) {
    car::PowertrainCollection engine;
    services.openCurve(services.context, &vehicle, 0xf1f5fbc7u, &engine);
    unsigned bits;
    std::memcpy(&bits, static_cast<const char*>(engine.base) + 0x58, 4);
    services.release(services.context, &engine);
    // The original copies the word before release, then FLD32 quiets it.
    volatile math::Calculation redline = std::bit_cast<float>(bits);
    return redline;
}
int SelectionTachometerCeiling(math::Calculation redline) {
    return CeilingFromInteger(math::IntegerConversion::ToInt32(redline));
}
void SelectionHudScreen::PublishTachometerCeiling(
    const car::PowertrainCollection& vehicle, const car::PowertrainRatingServices& services) {
    PublishTachometerCeiling(ReadSelectionRedline(vehicle, services));
}
void PublishSelectionPerformanceMeter(TwoStageSlider& meter, const volatile unsigned* share) {
    using Word = unsigned __attribute__((may_alias));
    const volatile Word& cell = *reinterpret_cast<const volatile Word*>(share);
    meter.control.SetValue(cell);
    volatile math::Calculation low = meter.control.lower;
    volatile math::Calculation incoming = std::bit_cast<float>(cell);
    math::Calculation selected = incoming > low ? incoming : low;
    const unsigned upper = meter.control.upperWord;
    if (!(selected < math::Calculation(std::bit_cast<float>(upper)))) {
        volatile math::Calculation loaded = std::bit_cast<float>(upper);
        selected = loaded;
    }
    meter.secondaryValue = math::StoreCalculation32(selected);
    meter.control.table->geometry(&meter.control);
}
void PublishSelectionPerformance(SelectionPerformanceServices& services,
    attrib::TuningReadbackSource& source, const attrib::TuningReadbackData& data,
    TwoStageSlider& acceleration, TwoStageSlider& topSpeed, TwoStageSlider& handling) {
    const unsigned key = services.Highlighted();
    if (key == 0xffffffffu) return;
    SelectionPerformanceRecord* const record = services.Record(key);
    volatile float shares[3]{};
    if (record != nullptr) {
        void* const handle = services.BindPhysics(record->collection);
        struct Release {
            SelectionPerformanceServices& services;
            void* handle;
            bool active = true;
            ~Release() noexcept(false) { if (active) services.Release(handle); }
        } release{services, handle};
        const unsigned char index = record->wideIndex;
        if (index != 0xff) services.ApplyCustomization(index, handle);
        attrib::BlendTuningReadback(source, handle, shares, data);
        release.active = false;
        services.Release(handle);
    }
    const auto* words = reinterpret_cast<const volatile unsigned*>(shares);
    PublishSelectionPerformanceMeter(acceleration, words + 2);
    PublishSelectionPerformanceMeter(topSpeed, words);
    PublishSelectionPerformanceMeter(handling, words + 1);
}
void RefreshSelectionTachometer(const char* const volatile& package, int ceiling,
    const SelectionTachometerArt& art, SelectionTachometerServices& services,
    GaragePanelPublication& publication) {
    void* const owner = services.IndexOwner();
    // These six art formats use only ordinary signed decimal conversions.
    // Keep the original 256-byte integer formatting/hash operation separate
    // from the address-bound i686 variadic argument cursor.
    const auto format = [](const char* text, int first, int second) {
        char buffer[256];
        std::sprintf(buffer, text, first, second);
        return str::Hash(buffer);
    };
    const unsigned key = format(art.indexName, 0, 0);
    const int hud = services.Index(owner, key);
    const unsigned lines = format(art.linesFormat, ceiling, hud);
    const auto publish = [&](unsigned widget, unsigned image) {
        void* const element = publication.Find(package, widget, 1);
        publication.Texture(element, image);
    };
    publish(0xc0721eb9u, lines);
    publish(0x05d19f25u, format(art.fillFormat, hud, 0));
    publish(0xd312f0cbu, format(art.needleFormat, hud, 0));
    if (services.Turbo()) {
        publish(0xc62ad685u, format(art.turboLinesFormat, hud, 0));
        publish(0x8fe2a217u, format(art.turboNeedleFormat, hud, 0));
        publication.Visibility(publication.Find(package, 0xc5d551b7u, 0), true);
    } else publication.Visibility(publication.Find(package, 0xc5d551b7u, 0), false);
}
void RefreshSelectionTachometerByRedline(const char* const volatile& package,
    const car::PowertrainCollection& vehicle, const car::PowertrainRatingServices& collections,
    const SelectionTachometerArt& art, SelectionTachometerServices& services,
    GaragePanelPublication& publication) {
    const int ceiling = SelectionTachometerCeiling(ReadSelectionRedline(vehicle, collections));
    RefreshSelectionTachometer(package, ceiling, art, services, publication);
}
} // namespace nfs::frontend
