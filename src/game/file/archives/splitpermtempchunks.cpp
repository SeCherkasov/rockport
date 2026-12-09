#include "core/original_data/shared/text_tokens.h"
#include "game/runtime/flow/launch_flags.h"
#include "game/video/playback/movie_playback_state.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/script/speedscript.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/file/bfile.h"
#include "game/file/filesystem/data_location.h"
#include "game/frontend/engine/fengine.h"
#include "game/string/string.h"
#include "game/world/streaming/track_streaming_completion.h"
#include "game/world/streaming/carloader.h"
#include "game/world/streaming/track_streamer_user_memory.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/text/game_language.h"
#include "game/video/playback/movie_catalog.h"
#include "game/video/playback/movie_player.h"
#include "game/memory/allocation/category_table.h"
#include "game/lua/runtime/lua_runtime.h"
#include "game/lua/state/value_stack.h"
#include "game/lua/tables/packed_table_writer.h"
#include "core/field.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/hash.h"
#include "core/original.h"
#include "game/attrib/legacy/class_008a3ae0.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/attrib/collections/collection_handle.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
void* FindNode_44ac30(const void* key);
using FindNode_44ac30Fn = void* (const void* key);
}  // namespace nfs::anim
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
using DefaultValuePtrFn = void* (unsigned);
}  // namespace nfs::attrib
namespace nfs::str {
int Format(char* destination, const char* format, ...);
using FormatFn = int (char* destination, const char* format, ...);
}  // namespace nfs::str
namespace nfs::sweep52 {
void* GetSingleton_525df0();
using GetSingleton_525df0Fn = void* ();
}  // namespace nfs::sweep52



// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
void* NFS_THISCALL CarLoader_AllocateUserMemory(void* self, unsigned size, unsigned nameWord);
}  // namespace nfs::anim
namespace nfs::attrib {
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib
namespace nfs::file {
int Exists(const char* path);
}  // namespace nfs::file
namespace nfs::memory {
void CallSecondHook_45d090();
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory
namespace nfs::str {
char* CopyN(char* dst, const char* src, unsigned count);
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::string {
int bMatchNameWithWildcard(const char* pattern, const char* text);
}  // namespace nfs::string
namespace nfs::sweep52 {
void NFS_THISCALL Init_525ef0(void* self, void* source);
}  // namespace nfs::sweep52



namespace nfs::file {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using FormatCountFn = int(char*, unsigned, const char*, unsigned);
using FormatTextFn = int(char*, unsigned, const char*, const char*);
using PublishTextFn = void(void*, unsigned, const char*, const char*);
using SingletonFn2 = void*();
using HeapAllocFn = void*(unsigned, unsigned);
using NeedsBufferFn = int(void*);
using FlushFn = void NFS_THISCALL(void*);
using ReadyCountFn = int();
using YieldFn = void(int);
using FormatIndexFn = int(char*, const char*, int);
using DoneCountFn = int NFS_THISCALL(void*);
using GetValuePtrFn = void* NFS_THISCALL(void*, unsigned, int);
using DefaultValuePtrFn = void*(int);
using TextCompareFn = int(const char*, const char*);
using BeginPassFn = int(void*);
using EndPassFn = void(void*, int);
using ResetReportFn = void();
using MatchTokenFn = int(const char*, const char*);
using NextTokenFn = bool NFS_THISCALL(void*);
using PrintFn = int(char*, const char*, ...);
using StampFn = int();
using ExistsFn = int(const char*);
using PrepareFn = void();
using CopyCappedFn = char*(char*, const char*, unsigned);
using SubmitLoadFn = void NFS_THISCALL(void*, void*);

void QueueTransferNotification(void* owner) {
    void* const subject = At<void* volatile>(owner, 0x4);
    void* const registry = Global<void* volatile>(NFS_AT(publishedFrontendController));
    auto* const engine = At<frontend::FEngine* volatile>(registry, 0x0);
    // QueueMessage carries the key and command as opaque 32-bit words.
    engine->QueueMessage(reinterpret_cast<void*>(0xc3960eb9u), nullptr, subject,
                         reinterpret_cast<void*>(0xffffffffu), nullptr);
}

}  // namespace

// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// 0x005f6ba0 -- publishes one named record into the capture target and, when
// asked, closes the target afterwards.
//
// The whole body is gated by the byte at +0x3d: cleared, it does nothing at
// all. `Name` (hash 0x3e225ec1) is read out of the attribute collection held
// at +0x28 twice -- once for the text itself, once to test it against the
// literal "done" at 0x008a3878 -- and the original re-reads +0x28 for the
// second read rather than keeping the first pointer. 0x00890978 is the spare
// name of the attribute database: it points at a NUL, so a missing collection
// measures as an empty string and hashes to nothing.
//
// The two-word header is built in the frame as a pair of words -- flags low,
// row count high -- and published as one dword, which is how the original
// reads it back.
void NFS_THISCALL PublishNamedRecord_5f6ba0(void* self, int finish) {
    auto* const obj = static_cast<::nfs::attrib::Class_008A3AE0*>(self);
    if (obj->field_3d == 0) {
        return;
    }

    const char* text = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    if (obj->field_28 != nullptr) {
        void* held = ::nfs::Named<GetValuePtrFn>(&::nfs::attrib::GetValuePtr)(
            &At<unsigned char>(obj->field_28, 0x4), 0x3e225ec1u, 0);
        if (held == nullptr) {
            held = ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(4);
        }
        text = At<const char*>(held, 0x0);
    }
    const unsigned length = ::nfs::str::Length(text);

    bool done = false;
    if (obj->field_28 != nullptr) {
        void* held = ::nfs::Named<GetValuePtrFn>(&::nfs::attrib::GetValuePtr)(
            &At<unsigned char>(obj->field_28, 0x4), 0x3e225ec1u, 0);
        if (held == nullptr) {
            held = ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(4);
        }
        if (::nfs::Named<TextCompareFn>(&::nfs::str::Compare)(
                At<const char*>(held, 0x0),
                reinterpret_cast<const char*>(NFS_AT(doneStatusToken))) == 0) {
            done = true;
        }
    }

    unsigned hash = 0;
    if (length > 0) {
        hash = ::nfs::HashString_5cc240(text);
    }

    unsigned short flags = 0;
    unsigned short rows = 0;
    if (obj->field_3c != 0) {
        flags = 1;
    }
    if (done) {
        flags = static_cast<unsigned short>(flags | 2u);
    }

    void* const target = lua::LuaRuntime::Current()->Interpreter();
    const int saved = ::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(target));
    if (!done) {
        static_cast<::nfs::lua::ValueStack*>(target)->PushString(static_cast<const char*>(At<void*>(obj->field_c, 0x0)));
        static_cast<::nfs::lua::ValueStack*>(target)->GetTable(-10000);
        if (static_cast<::nfs::lua::ValueStack*>(target)->Kind(-1) == 5) {
            void* held = ::nfs::Named<GetValuePtrFn>(&::nfs::attrib::GetValuePtr)(
                &obj->field_4, 0xe4542e9bu, 0);
            if (held == nullptr) {
                held = ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(1);
            }
            const int persistent = At<unsigned char>(held, 0x0) == 0 ? 1 : 0;
            rows = static_cast<unsigned short>(
                ::nfs::lua::PackedTableWriter::Write(
                    static_cast<::nfs::lua::ValueStack*>(target), nullptr,
                    static_cast<unsigned>(persistent)));
        }
    }

    const unsigned size = rows + 8u;
    void* held = ::nfs::Named<GetValuePtrFn>(&::nfs::attrib::GetValuePtr)(
        &obj->field_4, 0xe4542e9bu, 0);
    if (held == nullptr) {
        held = ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(1);
    }
    void* const pool = ::nfs::attrib::GameplayManager::Current();
    const unsigned kind = At<unsigned char>(held, 0x0);
    const auto* const handle = reinterpret_cast<const attrib::CollectionHandle*>(&obj->field_4);
    const unsigned key = handle->Key();
    void* record = static_cast<attrib::GameplayManager*>(pool)->AllocateStateBlock(
        key, size, static_cast<unsigned char>(kind) != 0);
    if (record != nullptr) {
        At<unsigned>(record, 0x0) = hash;
        At<unsigned>(record, 0x4) =
            flags | (static_cast<unsigned>(rows) << 16);
        record = &At<unsigned char>(record, 0x8);
        if (rows > 0) {
            void* row = ::nfs::Named<GetValuePtrFn>(&::nfs::attrib::GetValuePtr)(
                &obj->field_4, 0xe4542e9bu, 0);
            if (row == nullptr) {
                row = ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(1);
            }
            const int persistent = At<unsigned char>(row, 0x0) == 0 ? 1 : 0;
            ::nfs::lua::PackedTableWriter::Write(
                static_cast<::nfs::lua::ValueStack*>(target), static_cast<unsigned char*>(record),
                static_cast<unsigned>(persistent));
        }
    }
    static_cast<::nfs::lua::ValueStack*>(target)->SetTop(saved);

    if (static_cast<unsigned char>(finish) != 0) {
        static_cast<::nfs::lua::ValueStack*>(target)->PushString(static_cast<const char*>(At<void*>(obj->field_c, 0x0)));
        static_cast<::nfs::lua::ValueStack*>(target)->PushNil();
        static_cast<::nfs::lua::ValueStack*>(target)->SetTable(-10000);
        obj->field_3d = 0;
    }
}

// 0x00659290 -- writes one line of the allocation report, and adds the amount
// to whichever column of the table the report's own rules put it in.
//
// The rules live in a parsed text file the parser at the seventh argument
// walks: a "IGNORE:" section naming allocations that are not reported at all,
// and "HEADING:" sections naming the column an allocation belongs under. The
// heading's own tokens are kept in eight slots as the walk descends, and the
// tail of that array is cleared at every heading so a shallow heading does not
// inherit the previous one's deeper names. Nothing bounds the index the parser
// hands back, and neither does the original.
//
// The name matched against "Track Streaming Buffer" is the one case whose
// amount is reported net: the running total at 0x009b2c64 is subtracted from
// it, and nothing else in the body does that.
void ReportAllocationLine_659290(const char* name, int amount, int depth,
                                 int* ignored, int* uncategorized, int unused,
                                 void* columns, void* parser, void* sink) {
    static_cast<void>(unused);
    ::nfs::Named<ResetReportFn>(&::nfs::memory::CallSecondHook_45d090)();

    bool handled = false;
    if (*name == '\0') {
        int column = static_cast<::nfs::memory::AllocationCategoryTable*>(columns)->Find(
            reinterpret_cast<const char*>(NFS_AT(rdata_008A8CD4)), 0, -1);
        if (column >= 0) {
            column = static_cast<::nfs::memory::AllocationCategoryTable*>(columns)->Find(
                reinterpret_cast<const char*>(NFS_AT(rdata_008A8CC0)), 1, column);
            if (column >= 0) {
                At<int>(columns,
                        static_cast<unsigned>((column * 3 + 3) * 4)) += amount;
            }
        }
        handled = true;
    }

    At<int>(parser, 0x160) = 0;
    if (!handled) {
        while (::nfs::script::SpeedScript::FindNextCommand(
                   parser, reinterpret_cast<const char*>(NFS_AT(rdata_008A8CB8))) != 0) {
            const char* const token = ::nfs::script::SpeedScript::ReadArgument(parser);
            if (::nfs::Named<MatchTokenFn>(&::nfs::string::bMatchNameWithWildcard)(token, name) != 0) {
                *ignored += amount;
                handled = true;
                break;
            }
        }
    }

    At<int>(parser, 0x160) = 0;
    if (handled) {
        return;
    }

    char* const line = &NFS_OBJ(bss_00925F80, .text[0]);
    const char* slots[8];

    for (;;) {
        if (::nfs::script::SpeedScript::FindNextCommand(
                parser, reinterpret_cast<const char*>(NFS_AT(rdata_008A8CAC))) == 0) {
            *uncategorized += amount;
            const int column = static_cast<::nfs::memory::AllocationCategoryTable*>(columns)->Find(
                reinterpret_cast<const char*>(NFS_AT(rdata_008A8C5C)), 0, -1);
            if (column >= 0) {
                At<int>(columns,
                        static_cast<unsigned>((column * 3 + 3) * 4)) += amount;
            }
            ::nfs::Named<::nfs::str::FormatFn>(&::nfs::str::Format)(
                line, reinterpret_cast<const char*>(NFS_AT(rdata_008A8C38)), name, amount);
            const unsigned length = ::nfs::str::Length(line);
            static_cast<BFile*>(sink)->Write(line, length);
            return;
        }

        const int level = ::nfs::script::SpeedScript::ReadNumberArgument(parser);
        const int index = ::nfs::script::SpeedScript::ReadNumberArgument(parser);
        slots[index] = ::nfs::script::SpeedScript::ReadArgument(parser);
        if (index + 1 < 8) {
            ::nfs::ZeroWordsBlock(&slots[index + 1],
                                  static_cast<unsigned>(8 - (index + 1)));
        }

        bool found = false;
        while (::nfs::script::SpeedScript::HasNextArgument(parser)) {
            const char* const text = ::nfs::script::SpeedScript::ReadArgument(parser);
            if (::nfs::Named<TextCompareFn>(&::nfs::str::Compare)(
                    text, reinterpret_cast<const char*>(NFS_AT(rdata_008A8CA0))) != 0) {
                continue;
            }
            const char* const again = ::nfs::script::SpeedScript::ReadArgument(parser);
            if (::nfs::Named<MatchTokenFn>(&::nfs::string::bMatchNameWithWildcard)(again, name) == 0) {
                continue;
            }
            if (level == depth) {
                found = true;
                break;
            }
        }
        if (!found) {
            continue;
        }

        const bool streaming =
            ::nfs::Named<TextCompareFn>(&::nfs::str::Compare)(
                name, reinterpret_cast<const char*>(NFS_AT(rdata_008A8C88))) == 0;
        const char* const first = slots[0];
        const char* const second = slots[1];
        const int net = streaming
                            ? static_cast<int>(static_cast<unsigned>(amount) -
                                               NFS_OBJ(carLoaderStorage, .field_64))
                            : amount;

        int column = static_cast<::nfs::memory::AllocationCategoryTable*>(columns)->Find(first, 0, -1);
        if (column >= 0) {
            if (second != nullptr) {
                column = static_cast<::nfs::memory::AllocationCategoryTable*>(columns)->Find(
                    second, 1, column);
                if (column >= 0) {
                    const char* const third = slots[2];
                    if (third != nullptr) {
                        column = static_cast<::nfs::memory::AllocationCategoryTable*>(columns)->Find(
                            third, 2, column);
                    }
                }
            }
            if (column >= 0) {
                At<int>(columns,
                        static_cast<unsigned>((column * 3 + 3) * 4)) += net;
            }
        }

        ::nfs::Named<::nfs::str::FormatFn>(&::nfs::str::Format)(line,
                                     reinterpret_cast<const char*>(NFS_AT(rdata_008A8C78)),
                                     first, second, name, amount);
        const unsigned length = ::nfs::str::Length(line);
        static_cast<BFile*>(sink)->Write(line, length);
        return;
    }
}

// 0x00559680 -- the handler for event kind 7, and a no-op for every other
// kind, which is what the `true` on the early path says to its caller.
//
// The movie code goes into the request even when the catalog returns -1.
//
// The path is built twice on purpose: once with the stamp at 0x008F41C0, and
// again without it when the stamped path names nothing on disk. Both builds
// write into the same buffer, so the second overwrites the first.
bool NFS_THISCALL HandleLoadEvent_559680(void* self, void* event) {
    if (At<int>(event, 0x18) != 7) {
        return true;
    }

    if (Global<int>(NFS_AT(retailSkipMovies)) != 0) {
        QueueTransferNotification(self);
    }

    const char* const name = At<const char*>(event, 0x24);
    const int code = ::nfs::video::MovieCatalog::FindCode(name);

    char path[0x40];
    GameDataLocation::BuildMoviePath(
        path, 0x40, name, ::nfs::text::GameLanguage::Current());
    if (::nfs::text::GameLanguage::Current() != 0 &&
        ::nfs::Named<ExistsFn>(&::nfs::file::Exists)(path) == 0) {
        GameDataLocation::BuildMoviePath(path, 0x40, name, 0);
    }
    if (::nfs::Named<ExistsFn>(&::nfs::file::Exists)(path) == 0) {
        QueueTransferNotification(self);
        return false;
    }

    ::nfs::Named<::nfs::sweep52::GetSingleton_525df0Fn>(&::nfs::sweep52::GetSingleton_525df0)();

    // 0x118 bytes: nine words of request and a 0x100-byte path behind them.
    unsigned char request[0x118];
    At<int>(request, 0x8) = 0;
    At<unsigned>(request, 0x4) = 0xa0000u;
    At<unsigned char>(request, 0x14) = 0;
    At<int>(request, 0x0) = 0;
    At<unsigned char>(request, 0x18) = 0;
    At<unsigned char>(request, 0x15) =
        static_cast<unsigned char>(Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) != 0 ? 1 : 0);
    At<unsigned char>(request, 0x16) = 0;
    At<unsigned char>(request, 0x17) = 0;
    At<int>(request, 0xc) = 0;
    At<int>(request, 0x10) = 0;
    ::nfs::Named<CopyCappedFn>(&::nfs::str::CopyN)(&At<char>(request, 0x18), path, 0x100u);
    At<unsigned char>(request, 0x16) = 1;
    At<int>(request, 0x10) = code;
    At<int>(request, 0xc) = 0;
    ::nfs::Named<SubmitLoadFn>(&::nfs::sweep52::Init_525ef0)(Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player)), request);

    video::MoviePlayer::PlayCurrent();
    return false;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x005f6ba0, nfs::file::PublishNamedRecord_5f6ba0);
NFS_DIAGNOSTIC_CODE(0x005f6ba0, nfs::file::PublishNamedRecord_5f6ba0);

NFS_BIND_CODE(0x00659290, nfs::file::ReportAllocationLine_659290);
NFS_DIAGNOSTIC_CODE(0x00659290, nfs::file::ReportAllocationLine_659290);

NFS_BIND_CODE(0x00559680, nfs::file::HandleLoadEvent_559680);
NFS_DIAGNOSTIC_CODE(0x00559680, nfs::file::HandleLoadEvent_559680);
