#pragma once

#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/text/sillytexturestreamermanager.h"
#include <cstddef>

namespace nfs::frontend {
// Only the shared screen prefix is owned here. The streamer is a borrowed
// interior object; its complete storage is not redeclared as screen padding.
struct PhotoFinishScreen {
    BaseScreen base;
    unsigned summaryStarted;
    unsigned cinematicStarted;
    unsigned mode;
    unsigned textureHash;

    static void* __attribute__((naked, noipa)) Create(void* setup);
    static void* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile& setup);
    static PhotoFinishScreen* NFS_THISCALL __attribute__((naked, noipa))
        Construct(PhotoFinishScreen* self, void* setup);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        DestroyEntry(PhotoFinishScreen* self);
    static PhotoFinishScreen* NFS_THISCALL __attribute__((naked, noipa))
        Delete(PhotoFinishScreen* self, unsigned flags);

    PhotoFinishScreen* Initialize(void* setup, volatile unsigned& allocationCell);
    void Destroy();
    void PublishSummary();
    void HandleMessage(unsigned key, volatile unsigned& callerCell);

private:
    static PhotoFinishScreen* __attribute__((noipa, force_align_arg_pointer))
        ConstructFromCell(PhotoFinishScreen* self, volatile unsigned& setup);
    static PhotoFinishScreen* __attribute__((noipa, force_align_arg_pointer))
        DeleteFromFlags(PhotoFinishScreen* self, const volatile unsigned char& flags);
    enum class Event {
        Plain, ExitSpeedTrap, Fade, Start, MainMenu, Results, Cinematic,
        CinematicFromRace, Sound, Slowdown, Abandon
    };
    static void PublishEvent(volatile unsigned& cell, Event event, unsigned value = 0,
                             unsigned extra = 0);
    void EmitNamed(unsigned name);
    SillyTextureStreamerManager* Streamer();
    void LoadFinishTexture();
    void FinishSpeedTrap(volatile unsigned& cell);
    void FinishRace(volatile unsigned& cell);
    void FinishWithoutRace(volatile unsigned& cell);
    unsigned CountRefusedEvents(unsigned rank, volatile unsigned& cell);
    void PopAndStart(volatile unsigned& cell);
    void OpenResults(volatile unsigned& cell);
    void AdvanceCinematic(volatile unsigned& cell);
    void BeginCinematic(volatile unsigned& cell);
    void SelectSummaryGroup(volatile unsigned& cell);
    void FinishCinematic(volatile unsigned& cell);
    static void SendNotice(volatile unsigned& cell);
};
static_assert(offsetof(PhotoFinishScreen, base) == 0);
static_assert(offsetof(PhotoFinishScreen, summaryStarted) == 0x2c);
static_assert(offsetof(PhotoFinishScreen, cinematicStarted) == 0x30);
static_assert(offsetof(PhotoFinishScreen, mode) == 0x34);
static_assert(offsetof(PhotoFinishScreen, textureHash) == 0x38);
static_assert(sizeof(PhotoFinishScreen) == 0x3c); // Borrowed prefix, not allocation size.
} // namespace nfs::frontend
