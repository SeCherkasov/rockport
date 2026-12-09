#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/track_selection_detail.h"

namespace nfs::frontend {
using namespace track_selection_detail;
void TrackSelectionScreen::Setup() {
    if (NameExists_516b50(Screens(), Text(NFS_AT(rdata_0089EF34))))
        return;
    unsigned language = 0;
    switch (At<unsigned>(Config(), 0x18)) {
    case 0: language = 0xc2d85652u; break;
    case 1: language = 0x3de80a85u; break;
    case 2: language = 0x136c5c90u; break;
    case 3: language = 0xd6d65640u; break;
    case 4: language = 0xe3afadc9u; break;
    case 5: language = 0x3070453au; break;
    default: break;
    }
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Screen(this)), 0xb71b576du, language);
    const char* const package = Screen(this);
    const unsigned name = CodeAt<unsigned(const char*)>(0x00573140u)(Text(NFS_AT(rdata_0089B148)));
    View(this)->mapWidget = SelectByName(package, reinterpret_cast<const void*>(name));
    RebuildTracks();
    PublishFields();
}
} // namespace nfs::frontend
