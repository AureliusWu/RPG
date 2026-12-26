#pragma once
#include "Tide.h"
#include <filesystem>
#include <fstream>

// Shared by packaged Windows and native preview. Each host gives us its own
// directory. No migration or write ever targets one of the two demo files.
namespace tide {
class SaveDesk {
    using Path=std::filesystem::path;
    Path folder;
    float retry=0;
    static Path file(const Path& home,int slot){
        constexpr const wchar_t* names[]={L"bell-01.sav",L"bell-02.sav",L"bell-03.sav"};
        return home/names[std::clamp(slot,0,2)];
    }
    static bool existsFile(const Path& path){
        std::error_code ec;
        return std::filesystem::exists(path,ec);
    }
    static bool read(const Path& p,std::string& data){
        std::ifstream f(p,std::ios::binary|std::ios::ate);
        if(!f)return false;
        const auto n=std::streamoff(f.tellg());
        if(n<1||n>65536)return false;
        data.resize(size_t(n));f.seekg(0);
        return bool(f.read(data.data(),n));
    }
    static bool archive(const Path& p){
        if(!existsFile(p))return true;
        std::error_code ec;
        for(int i=0;i<100;i++){
            const Path bad=p.wstring()+L".bad"+(i?std::to_wstring(i):std::wstring());
            if(existsFile(bad))continue;
            return std::filesystem::copy_file(p,bad,std::filesystem::copy_options::none,ec);
        }
        return false;
    }
    static bool write(const Path& filePath,const std::string& data){
        const Path staging=filePath.wstring()+L".part";
        std::ofstream out(staging,std::ios::binary|std::ios::trunc);
        out.write(data.data(),std::streamsize(data.size()));
        out.close();
        std::string check;
        if(!out||!read(staging,check)||check!=data)return false;
        std::error_code ec;
        std::filesystem::rename(staging,filePath,ec);
        return !ec&&read(filePath,check)&&check==data;
    }
    bool commit(const Game& g)const{
        if(!g.hasSave)return false;
        const auto bytes=g.serialize();
        Game validation;
        if(!validation.restore(bytes)||validation.serialize()!=bytes)return false;
        std::error_code ec;
        std::filesystem::create_directories(folder,ec);
        if(ec)return false;
        const auto path=file(folder,g.slot);
        const Path previous=path.wstring()+L".prev",part=path.wstring()+L".part";
        std::string old;
        if(read(path,old)&&validation.restore(old)){
            if(old==bytes)return true;
            if(!write(previous,old))return false;
        }else{
            // An interrupted first write can leave .part as the ONLY valid
            // copy. Protect it before opening the staging file with trunc.
            if(!archive(path))return false;
            if(!(read(previous,old)&&validation.restore(old))&&existsFile(part)){
                if(read(part,old)&&validation.restore(old)){
                    if(!archive(previous)||!write(previous,old))return false;
                }else if(!archive(part))return false;
            }
        }
        return write(path,bytes);
    }
    void select(Game& g,int index){
        Game next;
        next.slot=std::clamp(index,0,2);
        next.clock=g.clock;next.gamepad=g.gamepad;
        const Path current=file(folder,next.slot);
        bool occupied=false;
        std::string bytes;
        auto take=[&](const Path& name){
            if(!existsFile(name))return false;
            occupied=true;
            return read(name,bytes)&&next.restore(bytes);
        };
        if(!take(current)){
            if(take(current.wstring()+L".prev"))next.slotNote=L"上一次有效进度";
            else if(take(current.wstring()+L".part"))next.slotNote=L"已找回中断的进度";
            else if(!occupied&&next.slot==0&&(take(folder/L"eight-seas.sav")||take(folder/L"voyage.sav")))
                next.slotNote=L"继承试玩进度，保留原件";
            else if(occupied){next.slotDamaged=true;next.slotNote=L"未找到有效备份";}
        }
        g=std::move(next);
    }
public:
    void open(Game& g,const Path& root){
        folder=root;
        int selected=0;
        auto latest=std::filesystem::file_time_type::min();
        for(int i=0;i<3;++i){
            std::error_code ec;
            auto stamp=std::filesystem::last_write_time(file(folder,i),ec);
            if(!ec&&stamp>latest){latest=stamp;selected=i;}
        }
        select(g,selected);
    }
    void sync(Game& g,float dt,bool closing=false){
        if(folder.empty()||g.practicing())return;
        retry=std::max(0.f,retry-dt);
        if(g.hasSave&&(g.dirty||(g.changedArms&&!g.playing())||(closing&&g.playing()))){
            if(retry>0&&!closing){g.slotRequest=-1;return;}
            if(!commit(g)){
                g.slotRequest=-1;g.dirty=true;retry=2.f;
                g.slotNote=L"写入失败，请检查目录权限";
                g.message(L"存档写入失败，请检查目录权限。",4.f);
                return;
            }
            g.dirty=false;g.changedArms=false;g.slotDamaged=false;g.slotNote.clear();
        }
        if(!closing&&g.mode==Mode::Title&&g.slotRequest>=0)select(g,g.slotRequest);
    }
};
}
