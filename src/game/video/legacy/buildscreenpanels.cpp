#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
}  // namespace nfs::video



// BuildScreenPanels, EA library unit 15.

namespace nfs::video {
// ---------------------------------------------------------------------------
// 0x00800478 -- lay out the panels of one screen over the buffers that back
// them.
//
// cdecl, bare `ret`, one stack argument, nothing answered. It is four calls
// repeated over three groups of panels, and everything that differs between
// the groups is a stride: the whole body is a walk of pointers into one big
// object, and no value is read back from anything it builds.
//
// The three groups are two panels, two panels, and three by two by six. The
// last is nested rather than flat, and its pointers run *through* the nesting
// -- the original keeps them in registers across both the inner and the middle
// loop and never restarts them -- so they are declared outside the loops here
// for the same reason. Only the two bases at +0x3BA and its middle step of
// 0xC6 are restarted, and those are the two the original keeps on the frame.
void BuildScreenPanels_800478(void* screen) {
    using BindFn = void(void*, void*);
    BindFn* const BindA = ::nfs::CodeAt<BindFn>(0x0080023du);
    BindFn* const BindB = ::nfs::CodeAt<BindFn>(0x0080037du);
    using AttachFn = void(void*, void*, int);
    AttachFn* const Attach = ::nfs::CodeAt<AttachFn>(0x008085a4u);
    using LinkFn = void(void*, void*);
    LinkFn* const Link = ::nfs::CodeAt<LinkFn>(0x008086e6u);
    using PlaceFn = void(void*, int, void*, void*, int, int);
    PlaceFn* const Place = ::nfs::CodeAt<PlaceFn>(0x00808752u);

    unsigned char* const base = static_cast<unsigned char*>(screen);

    {
        unsigned char* panel = base + 0xa24;
        unsigned char* text = base + 0x9ac;
        unsigned char* art = base + 0x3100;
        unsigned char* name = base + 0x3a4;
        unsigned char* slot = base + 0x9c4;
        for (int left = 2; left != 0; --left) {
            BindA(name, slot);
            Attach(panel, slot, 0xc);
            Link(panel, art);
            Place(panel, 0, slot - 0x78, text, 0, 0);
            art += 0x80;
            name += 0xb;
            text += 0xc;
            panel += 0x90;
            slot += 0x30;
        }
    }

    {
        unsigned char* panel = base + 0x2fb0;
        unsigned char* name = base + 0x2f24;
        unsigned char* art = base + 0x4400;
        unsigned char* slot = base + 0x2f40;
        for (int left = 2; left != 0; --left) {
            BindB(name - 0x29c0, slot);
            Attach(panel, slot, 9);
            Link(panel, art);
            Place(panel, 0, slot - 0x8c, name, 0, 0);
            art += 0x80;
            name += 0xe;
            panel += 0xa8;
            slot += 0x38;
        }
    }

    {
        unsigned char* group = base + 0x3ba;
        unsigned char* art = base + 0x3200;
        unsigned char* panel = base + 0x1a74;
        unsigned char* text = base + 0x1204;
        unsigned char* slot = base + 0x13b4;
        for (int groups = 3; groups != 0; --groups) {
            unsigned char* section = group;
            for (int rows = 2; rows != 0; --rows) {
                unsigned char* name = section;
                for (int left = 6; left != 0; --left) {
                    BindA(name, slot);
                    Attach(panel, slot, 0xc);
                    Link(panel, art);
                    Place(panel, 0, slot - 0x870, text, 0, 0);
                    name += 0xb;
                    art += 0x80;
                    text += 0xc;
                    slot += 0x30;
                    panel += 0x90;
                }
                section += 0xc6;
            }
            group += 0x42;
        }
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00800478, nfs::video::BuildScreenPanels_800478);
NFS_DIAGNOSTIC_CODE(0x00800478, nfs::video::BuildScreenPanels_800478);
