#include "game/message/events/arena_storage.h"
#include "game/message/events/vector_event.h"
#include "game/message/events/event_scratch.h"
#include "game/lua/state/value_stack.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

using nfs::message::EventScratch;

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// Bodies of zMain.obj that have no file of their own yet.

namespace nfs::message {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Sixteen bytes handed over by value. The original opens the room with
// `sub esp,0x10` and fills it word by word, three times over, which is what
// MSVC does for a four-word structure argument.
struct Quad {
    unsigned a;
    unsigned b;
    unsigned c;
    unsigned d;
};

}  // namespace

// ---------------------------------------------------------------------------
// 0x0062D950 -- when the subject is of kind 2, hand the three fixed blocks and
// two of its fields to the recorder.
//
// cdecl, one argument, `ret`; the answer is always zero and the callers read
// it, so it is written rather than left to chance.
//
// The recorder is the object the counter at 0x00920390 points at, and the
// counter moves on by 0x50 before it is tested -- an entry is claimed whether
// or not it turns out to be there.
//
// The call takes sixty bytes: three sixteen-byte blocks copied out of
// 0x0091F170, 0x0091F180 and 0x0091F190, the word at 0x0091F1B8, and the
// subject's fields 1 and 2. Field 2 is fetched first and field 1 second --
// the original's order, which C++ would otherwise be free to swap, so each is
// taken into a named value before the call.
// ---------------------------------------------------------------------------
int RecordKindTwo_62d950(void* subject) {
    if (::nfs::lua::ValueStack::Count(
            static_cast<const ::nfs::lua::ValueStack*>(subject)) != 2) {
        return 0;
    }

    void* const sink = Global<void*>(::nfs::message::EventArenaCursorAddress());
    Global<void*>(::nfs::message::EventArenaCursorAddress()) = static_cast<unsigned char*>(sink) + 0x50;
    if (sink == nullptr) {
        return 0;
    }

    void* const second = const_cast<char*>(::nfs::lua::ScalarTextConversion::Text(
        static_cast<::nfs::lua::ValueStack*>(subject), 2));
    void* const first = const_cast<char*>(::nfs::lua::ScalarTextConversion::Text(
        static_cast<::nfs::lua::ValueStack*>(subject), 1));

    const Quad low = {EventScratch::Word(EventScratch::Slot::PositionX), EventScratch::Word(EventScratch::Slot::PositionY),
                      EventScratch::Word(EventScratch::Slot::PositionZ),
                      EventScratch::Word(EventScratch::Slot::PositionW)};
    const Quad mid = {EventScratch::Word(EventScratch::Slot::SecondQuad0), EventScratch::Word(EventScratch::Slot::SecondQuad1),
                      EventScratch::Word(EventScratch::Slot::SecondQuad2),
                      EventScratch::Word(EventScratch::Slot::SecondQuad3)};
    const Quad high = {EventScratch::Word(EventScratch::Slot::ThirdQuad0),
                       EventScratch::Word(EventScratch::Slot::ThirdQuad1),
                       EventScratch::Word(EventScratch::Slot::ThirdQuad2),
                       EventScratch::Word(EventScratch::Slot::ThirdQuad3)};

    static_cast<VectorEvent*>(sink)->Initialize({{low.a, low.b, low.c, low.d,
        mid.a, mid.b, mid.c, mid.d, high.a, high.b, high.c, high.d,
        EventScratch::Word(EventScratch::Slot::SourceKey),
        reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second)}});
    return 0;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0062d950, nfs::message::RecordKindTwo_62d950);
NFS_DIAGNOSTIC_CODE(0x0062d950, nfs::message::RecordKindTwo_62d950);
