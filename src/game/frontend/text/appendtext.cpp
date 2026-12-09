#include "game/frontend/widgets/chat_text_scroller.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int NFS_THISCALL MeasureLine_513650(void* self, const char* text);
}  // namespace nfs::frontend



// AppendText, zFe.obj.

namespace nfs::frontend {
// 0x00522F00, 80 bytes. Appends text to the scroll box line by line: each
// line's length is measured (0x00513650, thiscall, `ret 0x4`) and, while
// it plus one stays under 0x1000 (signed), appended (0x005136E0,
// thiscall, `ret 0x8`) and the spaces after it skipped; a line that does
// not fit ends the call before the reflow. With the text consumed the box
// is reflowed (0x00522E50, thiscall). thiscall, `ret 0x4`.
using Measure522f00Fn = int NFS_THISCALL(void* self, const char* text);
using Append522f00Fn = void NFS_THISCALL(void* self, const char* text,
                                         int count);

void NFS_THISCALL AppendText_522f00(void* self, const char* text) {
    while (*text != 0) {
        const int count =
            ::nfs::Named<Measure522f00Fn>(&::nfs::frontend::MeasureLine_513650)(self, text);
        if (count + 1 >= 0x1000) {
            return;
        }
        ::nfs::CodeAt<Append522f00Fn>(0x005136e0u)(self, text, count);
        text += count;
        while (*text == ' ') {
            ++text;
        }
    }
    ChatTextScroller::Reflow(static_cast<ChatTextScroller*>(self));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00522f00, nfs::frontend::AppendText_522f00);
NFS_DIAGNOSTIC_CODE(0x00522f00, nfs::frontend::AppendText_522f00);
