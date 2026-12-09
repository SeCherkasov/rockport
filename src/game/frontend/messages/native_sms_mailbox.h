#pragma once
#include "game/frontend/engine/native_frontend_events.h"
#include <array>
namespace nfs::render {class TextureArchive;}
namespace nfs::frontend::native {
class NativePackageRegistry;class NativeTextResources;
// Native ingress for the proved pending impound notification. Preparation of
// both authored screens precedes every saved queue/inbox edit.
class NativeSmsMailbox {
public:
    bool Pump(std::span<const std::uint8_t> profile,bool canDeliver,
              NativePackageRegistry&,NativeTextResources&,const render::TextureArchive&,
              std::vector<std::uint8_t>& updated,std::string& error);
    bool OpenExistingMessage(std::span<const std::uint8_t> profile,unsigned id,
              NativePackageRegistry&,NativeTextResources&,const render::TextureArchive&,
              std::vector<std::uint8_t>& updated,std::string& error);
    bool Active()const{return active_;}
    bool Reader()const{return reader_;}
    NativePackage* ReaderBackground(){return active_&&reader_?&mailbox_:nullptr;}
    NativePackage* Package(){return active_?(reader_?&message_:&mailbox_):nullptr;}
    void Input(MainMenuEvent);
    void Advance(std::int32_t);
    std::uint32_t ButtonGuid(std::uint32_t)const;
    unsigned CurrentId()const{return selected_;}
private:
    bool Open(NativePackageRegistry&,NativeTextResources&,const render::TextureArchive&,std::string&);
    void Start(NativePackage&,FrontendEvents&);
    void Drain();
    void OpenReader();
    void PublishMailbox();
    void PublishReader();
    void Label(NativePackage&,unsigned,unsigned,std::u16string_view={});
    std::vector<unsigned> Rows()const;
    unsigned selected_=120,first_=0,line_=0;
    bool active_=false,reader_=false,career_=false;
    std::vector<unsigned> readPending_;
    std::array<std::array<std::uint8_t,4>,150> records_{};
    std::vector<std::u16string> lines_;
    NativePackage mailbox_,message_;
    const NativePackage *mailboxSource_=nullptr,*messageSource_=nullptr;
    NativeTextResources* text_=nullptr;
    FrontendEvents mailboxEvents_,messageEvents_;
};
}
