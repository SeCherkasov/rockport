#pragma once

#include "game/frontend/widgets/fe_toggle_widget.h"

namespace nfs::frontend {

// Field names retain offsets where the profile's UI meaning is not established.
enum class OnlineProfileText { Field3c, FieldFc };
enum class OnlineProfilePresence { Field7c, Field9c };
enum class OnlineProfileFlag { Field14c, Field14d, OwnerField141 };

// Borrowed common row prefix; derived text/date controls retain their own tail.
struct __attribute__((may_alias)) OnlineProfileSettingsRow {
    FEToggleWidget row;

    unsigned DrawProfileText(OnlineProfileText field);
    unsigned DrawPresenceOpaque(OnlineProfilePresence field, unsigned incomingEax);
    unsigned DrawOwnedText();
    unsigned DrawMemberText();
    unsigned DrawMemberPresence();
    unsigned DrawBirthday();
    unsigned DrawIndexedName();
    unsigned DrawTitleOpaque(unsigned title, unsigned incomingEax);
    unsigned ToggleFlag(OnlineProfileFlag field, unsigned key);

private:
    unsigned AcceptAndRedraw(unsigned key);
    unsigned PublishTitleOpaque(unsigned title, unsigned incomingEax);
};

struct __attribute__((may_alias)) OnlineProfileOwnedTextRow {
    OnlineProfileSettingsRow prefix;
    unsigned char unk_5c[0x130];
    const char* text;
};

// Three message-table callbacks select a mode and recompute its editable flag.
// The opaque reply is compatibility state, with no application-level meaning.
class OnlineProfilePreferences {
public:
    static unsigned ApplyModeMessage(unsigned kind, unsigned mode,
                                     unsigned incomingEax);
};

static_assert(sizeof(OnlineProfileSettingsRow) == 0x5c);
static_assert(offsetof(OnlineProfileOwnedTextRow, text) == 0x18c);

}  // namespace nfs::frontend
