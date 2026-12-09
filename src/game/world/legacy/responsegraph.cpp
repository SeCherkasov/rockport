#include "core/original_data/shared/text_tokens.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/script/speedscript.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include "game/world/parameters/response_tuning.h"

#include <type_traits>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void* NFS_THISCALL Open_4641b0(void* self, const void* source, const char* text, int with_handler);
}  // namespace nfs::memory
namespace nfs::net {
void* NFS_THISCALL Conf_78b700(void* self);
}  // namespace nfs::net
namespace nfs::str {
int Format(char* destination, const char* format, ...);
int ToLong(const char* text);
}  // namespace nfs::str



// 0x007353B0, zWorld.obj: two tuning tables and one threshold, read out of the
// configuration record the network singleton carries and parsed by SpeedScript.
//
// The record is a flat text of "NAME=value" lines. 0x0083A670 finds one by
// name and 0x0083B210 copies its value into a buffer of 0x80 bytes, putting a
// fallback there when the name is absent -- an empty string for the two
// graphs, and "51" for the threshold.
//
// The value is then wrapped back into a line of its own, "GRAPH: <value>" or
// "REMAP: <value>", because SpeedScript parses statements and not bare lists.
// The script object is 0x268 bytes and lives on the frame; the original keeps
// two of them side by side, the second one only built when the remap value
// came back non-empty.
//
// The tables are written in place, at 0x009032B0 (sixteen floats) and at
// 0x00905DE8 (four). Each loop stops on the first argument the parser will not
// give as well as at the end of its table, so a short list leaves the rest of
// the table as it was.
//
// The remap key carries the argument: "RESPONSE_REMAP%d". That is the only use
// the one stack word has, and the body reads nothing out of ecx.
//
// The exception frame the original wraps around the two script objects is not
// reproduced: the module is built without unwinding, and both objects are
// closed on every path that opened them.

namespace nfs::world {

constinit ResponseGraphSettings responseGraphSettings = {
    51, {},
    {
        0.0f, 10.0f, 0.0f, 5.0f, 0.0f, 5.0f, 0.0f, 0.0f,
        2.0f, 10.0f, 1.0f, 0.0f, 2.0f, 0.0f, 0.0f, 0.0f
    }
};
constinit ResponseRemapTable responseRemapRates = {16.0f, 8.0f, 4.0f, 2.0f};

namespace {

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using ConfFn = void* NFS_THISCALL(void* self);
using FormatFn = int(char* destination, const char* format, ...);
using LengthFn = unsigned(const char* text);
using ToLongFn = int(const char* text);
using OpenFn = void* NFS_THISCALL(void* self, const void* source,
                                  const char* text, int with_handler);

constexpr auto kOwner = NFS_DATA_LOCATION(networkUseLobbies);
constexpr auto kGraphCells = std::extent_v<decltype(ResponseGraphSettings::graph)>;
constexpr auto kRemapCells = std::extent_v<ResponseRemapTable>;
static_assert(kGraphCells == 16 && kRemapCells == 4);

constexpr auto kResponseGraph = NFS_DATA_LOCATION(rdata_008B4738);  // "RESPONSE_GRAPH"
constexpr auto kGraph = NFS_DATA_LOCATION(rdata_008B4730);          // "GRAPH"
constexpr auto kNameAndValue = NFS_DATA_LOCATION(namedValueFormat);   // "%s: %s"
constexpr auto kGraphScript = NFS_DATA_LOCATION(rdata_008B4720);    // "GRAPH_SCRIPT"
constexpr auto kMinCheat = NFS_DATA_LOCATION(rdata_008B4708);       // "MIN_CHEAT_THRESHOLD"
constexpr auto kFiftyOne = NFS_DATA_LOCATION(rdata_008B4708, 0x14);       // "51"
constexpr auto kResponseRemap = NFS_DATA_LOCATION(rdata_008B46F4);  // "RESPONSE_REMAP%d"
constexpr auto kRemap = NFS_DATA_LOCATION(remapFieldToken);          // "REMAP"
constexpr auto kRemapScript = NFS_DATA_LOCATION(rdata_008B46DC);    // "REMAP_SCRIPT"
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);          // ""

constexpr unsigned kScriptBytes = 0x268u;
constexpr int kValueBytes = 0x80;

// The value of one name, or the fallback when the record does not carry it.
void ValueOf(const char* record, const char* name, char* value,
             const char* fallback) {
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(record, name), value, kValueBytes,
        fallback);
}

}  // namespace

// The one caller (0x0055D813) loads ecx with the object at 0x009B0FA0
// before the call, so this is a member; the body never touches `this`
// and takes its owner from 0x009B4174 instead.
void NFS_THISCALL ReadResponseTuning_7353b0(void* self, int index) {
    static_cast<void>(self);
    if (Global<void*>(NFS_LOCATION_ADDRESS(kOwner)) == nullptr) {
        return;
    }
    void* const record = ::nfs::Named<ConfFn>(&::nfs::net::Conf_78b700)(
        ::nfs::net::LobbyCore::Global());
    if (record == nullptr) {
        return;
    }

    char value[kValueBytes];
    char line[0x100];
    alignas(4) unsigned char graph[kScriptBytes];

    ValueOf(static_cast<const char*>(record), Text(NFS_LOCATION_ADDRESS(kResponseGraph)), value,
            Text(NFS_LOCATION_ADDRESS(kEmpty)));
    ::nfs::Named<FormatFn>(&::nfs::str::Format)(line, Text(NFS_LOCATION_ADDRESS(kNameAndValue)),
                                         Text(NFS_LOCATION_ADDRESS(kGraph)), value);
    ::nfs::Named<OpenFn>(&::nfs::memory::Open_4641b0)(graph, Text(NFS_LOCATION_ADDRESS(kGraphScript)), line, 0);
    if (::nfs::script::SpeedScript::TakeNextEvent(graph) != nullptr) {
        float* const cells = ResponseGraph().graph;
        for (unsigned cell = 0; cell < kGraphCells; ++cell) {
            if (::nfs::script::SpeedScript::HasNextArgument(graph) == 0) {
                break;
            }
            cells[cell] = static_cast<float>(
                ::nfs::script::SpeedScript::ReadFloatArgument(graph));
        }
    }

    ValueOf(static_cast<const char*>(record), Text(NFS_LOCATION_ADDRESS(kMinCheat)), value,
            Text(NFS_LOCATION_ADDRESS(kFiftyOne)));
    ResponseGraph().minimumCheatThreshold =
        ::nfs::Named<ToLongFn>(&::nfs::str::ToLong)(value);

    ::nfs::Named<FormatFn>(&::nfs::str::Format)(line, Text(NFS_LOCATION_ADDRESS(kResponseRemap)), index);
    ValueOf(static_cast<const char*>(record), line, value, Text(NFS_LOCATION_ADDRESS(kEmpty)));
    if (static_cast<int>(::nfs::CodeAt<LengthFn>(0x00460c50u)(value)) > 0) {
        alignas(4) unsigned char remap[kScriptBytes];

        ::nfs::Named<FormatFn>(&::nfs::str::Format)(line, Text(NFS_LOCATION_ADDRESS(kNameAndValue)),
                                             Text(NFS_LOCATION_ADDRESS(kRemap)), value);
        ::nfs::Named<OpenFn>(&::nfs::memory::Open_4641b0)(remap, Text(NFS_LOCATION_ADDRESS(kRemapScript)), line, 0);
        if (::nfs::script::SpeedScript::TakeNextEvent(remap) != nullptr) {
            float* const cells = ResponseRemapRates();
            for (unsigned cell = 0; cell < kRemapCells; ++cell) {
                if (::nfs::script::SpeedScript::HasNextArgument(remap) == 0) {
                    break;
                }
                cells[cell] = static_cast<float>(
                    ::nfs::script::SpeedScript::ReadNumberArgument(remap));
            }
        }
        ::nfs::script::SpeedScript::ReleaseBuffers(remap);
    }

    ::nfs::script::SpeedScript::ReleaseBuffers(graph);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007353b0, nfs::world::ReadResponseTuning_7353b0);
NFS_DIAGNOSTIC_CODE(0x007353b0, nfs::world::ReadResponseTuning_7353b0);
