#pragma once
#include "game/frontend/text/milestone_description.h"
namespace nfs::frontend {
struct MilestonePanelRecord {
    volatile unsigned kind;
    void* volatile source;
    volatile unsigned amount, limit, state;
};
struct NativeMilestoneRecordPanel;
struct MilestoneRecordPublication {
    virtual ~MilestoneRecordPublication() = default;
    virtual void Prepare(NativeMilestoneRecordPanel&, MilestonePanelRecord*, unsigned mode) = 0;
    virtual void Select(void* slot, unsigned script) = 0;
    virtual void Bind(void* slot, void* source) = 0;
    virtual void Text(void* slot, const char* text) = 0;
};
struct NativeMilestoneRecordPanel {
    void* volatile title;
    void* volatile meter;
    void* volatile figure;
    void* volatile mark;
    void* volatile spare;
    MilestoneRecordPublication& publication;
    GameMilestoneWording& wording;
    void Show(MilestonePanelRecord*, unsigned mode); // 5A1C90
private:
    void Mark(unsigned state, bool spareWhenOpen);
    void Close(MilestonePanelRecord&, const char*);
};
} // namespace nfs::frontend
