#include "game/race/status/race_publication.h"
#include "game/frontend/original_data/split_record_addresses.h"
#include "game/frontend/resources/hud_layout_resources.h"
#include "game/race/parameters/race_parameters.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { char* ToUpper(char*); }
namespace nfs::memory { int Format_4647e0(char*, int, const char*, ...); }
namespace nfs::file { int Exists(const char*); }
namespace nfs::frontend {
namespace {
template<class T> volatile T& At(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
const char* ProgressMap(unsigned char progress) {
    if (progress > 0xcu) return Text(NFS_AT(rdata_008A0E00));
    if (progress > 8u) return Text(NFS_AT(rdata_008A0DEC));
    return Text(NFS_AT(rdata_008A0DE0));
}
void SelectMinimapName(unsigned tracker, bool hasEvent, HudLayoutResources::Buffer name) {
    if (!hasEvent) {
        const unsigned state = At<unsigned>(NFS_AT(bss_0091CF90));
        const unsigned world = At<unsigned>(state + 0x10);
        memory::Format_4647e0(name.data, name.capacity, ProgressMap(At<unsigned char>(world + 0xb0)));
        return;
    }
    const auto* const event = reinterpret_cast<const race::RaceParameters*>(At<unsigned>(tracker + 0x1968));
    if (event == nullptr) return;
    if (event->ReadFlag(0x2b1f54f6u, 7u) != 0u) {
        const char* format;
        if (event->RegionIndex() == 0u) format = Text(NFS_AT(rdata_008A0E00));
        else if (event->RegionIndex() == 1u) format = Text(NFS_AT(rdata_008A0DEC));
        else format = Text(NFS_AT(rdata_008A0DE0));
        memory::Format_4647e0(name.data, name.capacity, format);
    } else {
        const char* const id = static_cast<const char*>(event->EventID());
        memory::Format_4647e0(name.data, name.capacity, Text(NFS_AT(rdata_008A0DD4)), id);
    }
}
void NormalizeMinimapName(HudLayoutResources::Buffer name) {
    for (int i = 0; i < name.capacity; ++i) if (name.data[i] == '.') name.data[i] = '_';
    str::ToUpper(name.data);
}
}
unsigned __attribute__((noipa)) HudLayoutResources::MinimapArguments(unsigned originalEax, volatile unsigned* incoming) {
    if (incoming[0] == 2u) return originalEax & 0xffffff00u;
    const unsigned tracker = At<unsigned>(::nfs::race::PublishedRaceStatus::Address());
    char* const path = reinterpret_cast<char*>(incoming[3]);
    if (tracker != 0u) {
        const bool hasEvent = At<unsigned>(tracker + 0x1960) != 0u;
        const int nameSize = static_cast<int>(incoming[2]);
        char* const name = reinterpret_cast<char*>(incoming[1]);
        const Buffer heldName{name, nameSize};
        SelectMinimapName(tracker, hasEvent, heldName);
        NormalizeMinimapName(heldName);
        // Native 57BFD5 samples original S20 after the ToUpper callback.
        const int pathSize = static_cast<int>(incoming[4]);
        memory::Format_4647e0(path, pathSize, Text(NFS_AT(trackHudLayoutResourceFormat)), name);
    }
    const unsigned reply = static_cast<unsigned>(file::Exists(path));
    return (reply & 0xffffff00u) | static_cast<unsigned>(reply != 0u);
}
bool HudLayoutResources::HasMinimapPackage(int mode, Buffer name, Buffer path) {
    volatile unsigned outgoing[5] = {static_cast<unsigned>(mode), reinterpret_cast<unsigned>(name.data),
        static_cast<unsigned>(name.capacity), reinterpret_cast<unsigned>(path.data), static_cast<unsigned>(path.capacity)};
    return static_cast<unsigned char>(MinimapArguments(0u, outgoing)) != 0u;
}
}
