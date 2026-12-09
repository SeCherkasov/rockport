#pragma once

namespace nfs::frontend {

// Required FE ownership/publication boundary. Widget arithmetic is performed
// by the consumers; these operations retain the element owner's semantics.
struct WidgetPublication {
    virtual ~WidgetPublication() = default;
    virtual void Extent(void* element, float* across, float* down) = 0;
    virtual void Origin(void* element, float* across, float* down) = 0;
    virtual void SetExtent(void* element, unsigned across, unsigned down) = 0;
    virtual void Place(void* element, unsigned across, unsigned down) = 0;
    virtual void ReadScale(void* element, float* across, float* down) = 0;
    virtual void WriteScale(void* element, unsigned across, unsigned down) = 0;
    virtual void Integer(void* element, int value) = 0;
    virtual void Number(void* element, double value) = 0;
    virtual void Caption(void* element, unsigned key) = 0;
    virtual void Script(void* element, unsigned key) = 0;
};

#if defined(__i386__)
WidgetPublication& LegacyWidgetPublication();
#endif

} // namespace nfs::frontend
