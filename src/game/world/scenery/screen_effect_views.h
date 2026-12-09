#pragma once

#include "core/original.h"
#include "game/world/legacy/screeneffectrecord.h"

namespace nfs::world {
// AddPalette holds the initial palette's payload cursors, but rereads this
// original pointer cell for the next count after a notice callback.
struct __attribute__((may_alias)) ScreenEffectPaletteInput {
    PaletteEffectRuntimePrefix* palette;
};

// Submit's averaging path reuses the original index word as its unsigned
// denominator scratch before later values/kind reads and notice callbacks.
struct __attribute__((may_alias)) ScreenEffectSubmissionInput {
    unsigned index;
    const float* values;
    unsigned replace;
    unsigned kind;
};

// The view owns one fixed five-slot controller. Palette records are borrowed
// from the shared database; applying/removing them does not own their storage.
struct __attribute__((may_alias)) ScreenEffectFrame : ScreenEffectRuntimePrefix {
    void Reset();
    void Advance(const float& seconds);
    void ApplyPalette(PaletteEffectRuntimePrefix&);
    void ApplyIncomingPalette(volatile ScreenEffectPaletteInput&);
    void RemovePalette(PaletteEffectRuntimePrefix&);
    void Submit(unsigned index, const float* values, unsigned replace, unsigned kind);
    void SubmitIncoming(volatile ScreenEffectSubmissionInput&);
    void RetireSlot(unsigned index);
    void SetKind(unsigned index, unsigned kind);
    unsigned Kind(unsigned index) const;
    void StoreParameter(unsigned slot, const float& value, unsigned parameter);

private:
    void PublishPaletteSlot(unsigned index, unsigned kind);
};

class ScreenEffectViews {
public:
    static void Update();
    static void ApplyVehicleTint(void* view);
};

ScreenEffectFrame* NFS_THISCALL ResetScreenEffectFrame(ScreenEffectFrame*);
void NFS_THISCALL AdvanceScreenEffectFrame(ScreenEffectFrame*, float seconds);
void NFS_THISCALL ApplyScreenEffectPalette(ScreenEffectFrame*, PaletteEffectRuntimePrefix*);
void NFS_THISCALL RemoveScreenEffectPalette(ScreenEffectFrame*, PaletteEffectRuntimePrefix*);
void NFS_THISCALL SubmitScreenEffect(ScreenEffectFrame*, unsigned index, const float* values, unsigned replace, unsigned kind);
void NFS_THISCALL RetireScreenEffectSlot(ScreenEffectFrame*, unsigned index);
void NFS_THISCALL SetScreenEffectKind(ScreenEffectFrame*, unsigned index, unsigned kind);
unsigned NFS_THISCALL GetScreenEffectKind(ScreenEffectFrame*, unsigned index);
void NFS_THISCALL StoreScreenEffectParameter(ScreenEffectFrame*, unsigned slot, float value, unsigned parameter);
// Native adapters repurpose the original index cell as a palette pointer before
// tail-calling the palette entry (including its RET4).
void NFS_THISCALL ActivateScreenEffectPalette(ScreenEffectFrame*, int index);
void NFS_THISCALL DeactivateScreenEffectPalette(ScreenEffectFrame*, int index);
} // namespace nfs::world
