#pragma once

namespace nfs::frontend::native {
// FEngHud::InitializeInfrastructure5A6600 initializes +330 to zero, and
// FinishInitialization leaves featureLow/high zero. RunUpdate selects features
// before SetWideScreenMode5696C0. Initial numeric/art binding is not this event.
class NativeHudFeatureState {
public:
    void Update(bool canShow) {
        active_=canShow && expanded_;
        expanded_=true;
    }
    bool Active() const {return active_;}
private:
    bool expanded_=false,active_=false;
};
}
