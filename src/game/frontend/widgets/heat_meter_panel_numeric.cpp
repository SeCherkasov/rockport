#include "game/frontend/widgets/heat_meter_panel_numeric.h"
#include "game/math/precision_arithmetic.h"
#include <cstdio>

namespace nfs::frontend {
void GarageHeatMeterPanel::Initialize(const char* package) {
    packageName = package; labelHash = 0; heldStatePublished = 0; heldStateEnabled = 0;
    meter.publication = &publication;
    meter.Initialize();
    const float heat = math::StoreCalculation32(rating.Actual());
    const char* const heldPackage = packageName;
    const float target = math::StoreCalculation32(rating.Current());
    meter.Bind(heldPackage, 1, 5, heat, target);
}
void GarageHeatMeterPanel::Update(GarageHeatRecord* record, int category, int cost) {
    UpdateArguments(record, category, cost);
}
void GarageHeatMeterPanel::UpdateArguments(GarageHeatRecord* const& recordArgument, const int& categoryArgument, const int& costArgument) {
    if (!(rating.runtime.CareerFlags() & 1u) && !rating.runtime.AllowHeat()) {
        publication.Select(packageName, 0xcffb7033u, 0x16a259u);
        publication.Visibility(publication.Find(packageName, 0x8d1559a4u, 0), false);
        publication.Visibility(meter.indicatorObject, false);
        publication.Visibility(publication.Find(packageName, 0x24c6bfadu, 0), false);
        publication.Visibility(publication.Find(packageName, 0xea903012u, 0), false);
        return;
    }
    const bool special = rating.runtime.BackRoom();
    GarageHeatRecord* const record = static_cast<GarageHeatRecord* const volatile&>(recordArgument);
    if (special) {
        const char* const package = packageName;
        const int category = static_cast<const volatile int&>(categoryArgument);
        const unsigned label = runtime.CategoryLabel(category);
        publication.Caption(package, 0x63ca8308u, label);
        publication.Text(packageName, 0x23d918feu, "1");
        const char* const costPackage = packageName;
        const int value = runtime.CategoryCost(static_cast<unsigned>(category));
        publication.Integer(costPackage, 0x83e3cd39u, static_cast<unsigned>(value));
    } else {
        if (record) publication.Integer(packageName, 0xdbb80eddu, record->price);
        else {
            GarageHeatRecord* const current = runtime.Selected();
            if (current) publication.Integer(packageName, 0xdbb80eddu, current->price);
            else publication.Text(packageName, 0xdbb80eddu, "-1");
        }
        const unsigned balance = runtime.Balance();
        publication.Integer(packageName, 0xc60adcfdu, balance);
        const char* const package = packageName;
        const int total = runtime.PendingCost(2);
        publication.Integer(package, 0x7a6d2f71u, static_cast<unsigned>(total));
        publication.Integer(packageName, 0xa91eda8au, static_cast<unsigned>(static_cast<const volatile int&>(costArgument)));
    }
    math::Calculation shown = rating.Actual();
    const math::Calculation minimum = meter.minimum;
    if (!(shown > minimum)) shown = minimum;
    const math::Calculation maximum = meter.maximum;
    if (!(shown < maximum)) shown = maximum;
    meter.value = math::StoreCalculation32(shown);
    math::Calculation target = rating.With(record ? &record->part : nullptr);
    const math::Calculation low = meter.minimum;
    const unsigned previous = meter.targetWord;
    volatile bool above = target > low;
    meter.previousTargetWord = previous;
    if (!above) target = low;
    const math::Calculation high = meter.maximum;
    if (!(target < high)) target = high;
    meter.target = math::StoreCalculation32(target);
    meter.Refresh();
}
void GarageHeatMeterPanel::RefreshLabel() {
    char text[64];
    const char* const localized = runtime.Localized(labelHash);
    std::snprintf(text, sizeof(text), "%s", localized);
    const unsigned language = runtime.Language();
    if (language != 2 && language != 13) {
        for (signed char* at = reinterpret_cast<signed char*>(text); *at; ++at)
            if (*at >= 'A' && *at <= 'Z') *at |= 0x20;
    }
    publication.Text(packageName, 0xb71b576du, text);
}
void GarageHeatMeterPanel::PointGroupAt(const char* package, unsigned node, unsigned tag) {
    publication.Visibility(publication.Find(package, 0xcffb7033u, 0), true);
    publication.Texture(publication.Find(packageName, 0xcffb7033u, 1), node);
    if (publication.HasTag(packageName, 0xcffb7033u, tag)) publication.Select(packageName, 0xcffb7033u, tag);
}
void GarageHeatMeterPanel::SelectRecordState(unsigned state) {
    switch (state) {
    case 1: publication.Select(packageName, 0xcffb7033u, 0x16a259u); return;
    case 2: PointGroupAt(packageName, 0xf0574bb2u, 0x5079c8f8u); return;
    case 3: PointGroupAt(packageName, 0xcffb7033u, 0x280164fu); return;
    default: return;
    }
}
int GarageHeatMeterPanel::PublishRecordState(GarageHeatRecord* record, unsigned held, unsigned first, unsigned second) {
    return PublishRecordStateArguments(record, held, first, second);
}
int GarageHeatMeterPanel::PublishRecordStateArguments(GarageHeatRecord* record, const unsigned& heldArgument, const unsigned& firstArgument, const unsigned& secondArgument) {
    if (record) {
        const unsigned high = record->state & 0xf0u;
        if (high == 0x10 || high == 0x20) {
            publication.Visibility(publication.Find(packageName, 0xd0582febu, 0), true);
            publication.Texture(publication.Find(packageName, 0xd0582febu, 1), high == 0x10 ? 0x696ae039u : 0x1a777e25u);
        } else publication.Visibility(publication.Find(packageName, 0xd0582febu, 0), false);
        const unsigned low = record->state & 15u;
        const unsigned held = low == 2 ? static_cast<const volatile unsigned&>(heldArgument) : 0;
        if (low == 2 && held) {
            if (heldStateEnabled) {
                const char* const package = packageName;
                heldStatePublished = 1;
                publication.Caption(package, 0xa6298e25u, held);
                publication.Select(packageName, 0xebc3e6b7u, 0x5079c8f8u);
            }
            SelectRecordState(2);
        } else {
            if (heldStatePublished) {
                const char* const package = packageName;
                heldStatePublished = 0;
                publication.Select(package, 0xebc3e6b7u, 0x33113acu);
            }
            const unsigned current = record->state;
            const char* const package = packageName;
            if ((current & 15u) == 3) PointGroupAt(package, 0xcffb7033u, 0x280164fu);
            else publication.Select(package, 0xcffb7033u, 0x16a259u);
        }
    }
    const unsigned first = static_cast<const volatile unsigned&>(firstArgument);
    publication.Integer(packageName, 0x6f25a248u, first);
    const unsigned second = static_cast<const volatile unsigned&>(secondArgument);
    return publication.Integer(packageName, 0xb2037bdcu, second);
}
} // namespace nfs::frontend
