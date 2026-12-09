#pragma once
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/legacy/statspanel.h"
#include "game/race/parameters/race_parameters.h"
#include <cstddef>

namespace nfs::frontend {
// Borrowed fields of the race record, not its allocation or timer extent.
struct PostRaceRacer {
    unsigned key;
    unsigned char unk_4[4];
    unsigned name;
    unsigned char unk_c[4];
    int place;
    unsigned char unk_14[8];
    unsigned char retired, disqualified, busted, abandoned, unk_20, finished;
    unsigned char unk_22[0xfe];
    union { float speed; unsigned speedWord; };
    unsigned char unk_124[8];
    unsigned splits[4];
    unsigned splitPlaces[4];
    unsigned char timer[1];
};
static_assert(offsetof(PostRaceRacer, place) == 0x10);
static_assert(offsetof(PostRaceRacer, retired) == 0x1c);
static_assert(offsetof(PostRaceRacer, finished) == 0x21);
static_assert(offsetof(PostRaceRacer, speed) == 0x120);
static_assert(offsetof(PostRaceRacer, splits) == 0x12c);
static_assert(offsetof(PostRaceRacer, splitPlaces) == 0x13c);
static_assert(offsetof(PostRaceRacer, timer) == 0x14c);

namespace post_race {
// Only observed session/database cells are described; ownership stays outside FE.
struct Session {
    unsigned char unk_0[0x1964];
    int mode;
    const race::RaceParameters* parameters;
    unsigned char unk_196c[0x34];
    int timeRowCount;
    unsigned char unk_19a4[0x2b60];
    int checkpointCount;
};
struct Profile { unsigned char unk_0[0x3b]; unsigned char metric; };
struct Database {
    unsigned char unk_0[0x10];
    Profile* profile;
    unsigned char unk_14[0x118];
    unsigned flags;
    unsigned char unk_130[0x6c];
    int onlinePlayers;
};
struct Link { Link* next; Link* previous; };
static_assert(offsetof(Profile, metric) == 0x3b);
static_assert(offsetof(Database, profile) == 0x10);
static_assert(offsetof(Session, mode) == 0x1964);
static_assert(offsetof(Link, previous) == 4);
static_assert(offsetof(Session, parameters) == 0x1968);
static_assert(offsetof(Session, timeRowCount) == 0x19a0);
static_assert(offsetof(Session, checkpointCount) == 0x4504);
static_assert(offsetof(Database, flags) == 0x12c);
static_assert(offsetof(Database, onlinePlayers) == 0x19c);
static_assert(sizeof(StatsPanel) == 0x18);
static_assert(offsetof(StatsPanel, pad_8) + 4 == 0xc);

Session* CurrentSession();
Database* CurrentDatabase();
PostRaceRacer* RacerAt(unsigned index);
bool IsOnline();
void ResetPanel(StatsPanel& panel);
void* Append(StatsPanel& panel, void* const volatile& entryCell);
void* Splice(StatsPanel& panel, void* entry);
void SelectRowGroup(StatsPanel& panel);
void SelectRowGroupDisarming(StatsPanel& panel, volatile int& credit);
const char* ColumnWidget(StatsPanel& panel, unsigned columnName);
unsigned CurrentLine(StatsPanel& panel);
const char* ColumnWidgetAtLine(StatsPanel& panel, unsigned columnName, unsigned line);
}

// Canonical observed prefix. Old field names are aliases for existing consumers.
// Unknown tail/padding is deliberately not initialized; this is not an allocation size.
struct PostRaceResultsScreen {
    union {
        BaseScreen base;
        struct {
            unsigned field_0;
            unsigned char unk_4[8];
            unsigned char field_c;
            unsigned char unk_d[3];
            char* field_10;
            unsigned char unk_14[0x18];
        };
    };
    StatsPanel panels[16];
    union {
        StatsPanel summary;
        struct {
            unsigned field_1ac;
            void* field_1b0;
            void* field_1b4;
            unsigned field_1b8;
            unsigned field_1bc;
            unsigned field_1c0;
        };
    };
    union { int waitingDialog; int field_1c4; };
    union { unsigned char stateByte; unsigned char field_1c8; };
    unsigned char unk_1c9[3];
    union { int racerCount; int field_1cc; };
    union { int winner; int field_1d0; };
    union { int selectedRacer; int field_1d4; };
    union { int lapCount; int field_1d8; };
    union { unsigned unk_1dc; unsigned field_1dc; };
    union { int raceKind; int field_1e0; };
    union { unsigned page; unsigned field_1e4; };
    union { PostRaceRacer* selectedRecord; void* field_1e8; };
    union { unsigned visibleRows; unsigned field_1ec; };
    union { unsigned titleKey; unsigned field_1f0; };
    unsigned char unk_1f4[8];
    union { unsigned char finalByte; unsigned char field_1fc; };

    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    PostRaceResultsScreen* Create(void* setup);
    PostRaceResultsScreen* Initialize(void* setup);
    void __attribute__((force_align_arg_pointer, noipa)) Destroy();
    static void NFS_THISCALL __attribute__((force_align_arg_pointer, noipa,
        optimize("no-optimize-sibling-calls"))) DestroyEntry(PostRaceResultsScreen* self);
    static PostRaceResultsScreen* __attribute__((force_align_arg_pointer, noipa))
    Delete(PostRaceResultsScreen* self, const volatile unsigned& flags);
    static PostRaceResultsScreen* NFS_THISCALL __attribute__((force_align_arg_pointer, noipa,
        optimize("no-optimize-sibling-calls"))) DeleteStorage(PostRaceResultsScreen* self, unsigned flags);
    void Refresh();
    StatsPanel& Panel(unsigned index);
    void BuildSummary();
    void BuildDetailedColumn(volatile unsigned& columnCell, volatile unsigned& racerCell);
    void HandleMessage(unsigned key, volatile unsigned& callerCell);

private:
    struct Creation;
    static PostRaceResultsScreen* CreateBorrowed(void* const volatile* originalSetup);

    void InitializeSummary();
    void InitializeRaceState(post_race::Session* session);
    void ChooseInitialRacer();
    void PublishInitialState();
    void FindFinishedRacer();
    void PublishRowVisibility();
    void RebuildPage();
    void PublishOfflineSelection();
    void PublishSummaryHeadings();
    void BuildSummaryRows(bool speedRows, unsigned unit);
    void PublishColumnHeadings();
    void BuildSplitRows(StatsPanel&, PostRaceRacer*, volatile unsigned&, volatile unsigned&);
    void BuildCheckpointRows(StatsPanel&, int column);
    void BuildTimedRows(StatsPanel&, PostRaceRacer*, int column,
                        volatile unsigned&, volatile unsigned&);
    void SelectDefaultChild();
    void ConfirmFinish();
    void MoveRacer(bool forward);
    void CyclePage();
    void UpdateOnline(volatile unsigned&);
    void LeaveResults(volatile unsigned&);
    void LeavePhoto(volatile unsigned&);
    bool PublishCountdown(volatile unsigned&);
    void UpdateWaitingDialog();
    enum class Event { Head, Plain, Leave };
    static void PublishEvent(volatile unsigned&, Event, unsigned credit);
    static void PostNotice();
};
static_assert(offsetof(PostRaceResultsScreen, base) == 0);
static_assert(offsetof(PostRaceResultsScreen, field_c) == 0xc);
static_assert(offsetof(PostRaceResultsScreen, field_10) == 0x10);
static_assert(offsetof(PostRaceResultsScreen, panels) == 0x2c);
static_assert(offsetof(PostRaceResultsScreen, summary) == 0x1ac);
static_assert(offsetof(PostRaceResultsScreen, field_1b0) == 0x1b0);
static_assert(offsetof(PostRaceResultsScreen, field_1b4) == 0x1b4);
static_assert(offsetof(PostRaceResultsScreen, field_1b8) == 0x1b8);
static_assert(offsetof(PostRaceResultsScreen, field_1bc) == 0x1bc);
static_assert(offsetof(PostRaceResultsScreen, field_1c0) == 0x1c0);
static_assert(offsetof(PostRaceResultsScreen, waitingDialog) == 0x1c4);
static_assert(offsetof(PostRaceResultsScreen, stateByte) == 0x1c8);
static_assert(offsetof(PostRaceResultsScreen, racerCount) == 0x1cc);
static_assert(offsetof(PostRaceResultsScreen, winner) == 0x1d0);
static_assert(offsetof(PostRaceResultsScreen, selectedRacer) == 0x1d4);
static_assert(offsetof(PostRaceResultsScreen, lapCount) == 0x1d8);
static_assert(offsetof(PostRaceResultsScreen, unk_1dc) == 0x1dc);
static_assert(offsetof(PostRaceResultsScreen, raceKind) == 0x1e0);
static_assert(offsetof(PostRaceResultsScreen, page) == 0x1e4);
static_assert(offsetof(PostRaceResultsScreen, selectedRecord) == 0x1e8);
static_assert(offsetof(PostRaceResultsScreen, visibleRows) == 0x1ec);
static_assert(offsetof(PostRaceResultsScreen, titleKey) == 0x1f0);
static_assert(offsetof(PostRaceResultsScreen, finalByte) == 0x1fc);
} // namespace nfs::frontend
