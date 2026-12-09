#pragma once

#include "game/math/calculation.h"
#include "game/frontend/widgets/widget_publication.h"

namespace nfs::frontend {

// Native live consumer state. These are process pointers and scalar aliases,
// not the serialized FE object layout. The owner supplies publication services.
struct SliderControl {
    struct Table {
        void (*geometry)(SliderControl*);
        void (*configure)(SliderControl*, unsigned, unsigned, unsigned, unsigned, unsigned);
    };
    const Table* volatile table;
    void* volatile frame;
    void* volatile bar;
    void* volatile unkC;
    void* volatile firstMarker;
    void* volatile secondMarker;
    void* volatile label;
    union { volatile float upper; volatile unsigned upperWord; };
    union { volatile float lower; volatile unsigned lowerWord; };
    union { volatile float previous; volatile unsigned previousWord; };
    union { volatile float value; volatile unsigned valueWord; };
    union { volatile float initial; volatile unsigned initialWord; };
    union { volatile float increment; volatile unsigned stepWord; };
    union { volatile float scale; volatile unsigned scaleWord; };
    WidgetPublication* publication;

    static const Table& NumericOperations();
    math::Calculation Value() const;
    bool Step(unsigned message);
    void Configure(unsigned low, unsigned high, unsigned increment,
                   unsigned current, unsigned width);
    void SetValue(unsigned value);
    void UpdateGeometry();
};

struct TwoStageSlider {
    SliderControl control;
    void* volatile secondBar;
    union { volatile float secondaryValue; volatile unsigned secondaryWord; };

    static const SliderControl::Table& NumericOperations();
    void Configure(unsigned low, unsigned high, unsigned increment,
                   unsigned current, unsigned secondary, unsigned width);
    void SetSecondaryValue(unsigned value);
    void UpdateGeometry();
};

struct TuningSlider {
    struct Table {
        void (*notify)(TuningSlider*, unsigned);
        void (*refresh)(TuningSlider*);
    };
    const Table* volatile table;
    volatile unsigned char accepted;
    void* volatile label;
    void* volatile valueText;
    void* volatile group;
    SliderControl left, right;
    volatile unsigned captionKey;
    union { volatile float minimum; volatile unsigned minimumWord; };
    union { volatile float maximum; volatile unsigned maximumWord; };
    union { volatile float value; volatile unsigned valueWord; };
    union { volatile float step; volatile unsigned stepWord; };
    volatile unsigned char enabled;
    WidgetPublication* publication;

    void Act(unsigned ignored, unsigned action);
    void SetRange(unsigned low, unsigned high, unsigned increment, unsigned current);
    void Refresh();
};

} // namespace nfs::frontend
