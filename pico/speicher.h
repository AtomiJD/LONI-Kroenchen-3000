#pragma once
// Dateien im Flash über LittleFS. Programme liegen unter /p, die bleibenden Feldplätze unter /f.
#include <string.h>
#include <stdio.h>
#include "littlefs/lfs.h"

struct Speicher {
    static constexpr int MaxNames=64, NameSize=21;
    lfs_t fs{};
    bool ready=false;

    // Formatiert nur, wenn noch nie ein Dateisystem da war oder es unlesbar ist.
    bool begin(const lfs_config* cfg) {
        ready=lfs_mount(&fs,cfg)==0;
        if (!ready) ready=lfs_format(&fs,cfg)==0 && lfs_mount(&fs,cfg)==0;
        if (ready) { lfs_mkdir(&fs,"p"); lfs_mkdir(&fs,"f"); }
        return ready;
    }
    // Erst eine zweite Datei schreiben, dann umbenennen. Ein Stromausfall lässt die alte Fassung heil.
    bool write(const char* path, const void* data, int size) {
        if (!ready) return false;
        lfs_file_t file;
        if (lfs_file_open(&fs,&file,"neu",LFS_O_WRONLY|LFS_O_CREAT|LFS_O_TRUNC)) return false;
        const bool good=lfs_file_write(&fs,&file,data,lfs_size_t(size))==size;
        const bool closed=lfs_file_close(&fs,&file)==0;
        if (good && closed && lfs_rename(&fs,"neu",path)==0) return true;
        lfs_remove(&fs,"neu");
        return false;
    }
    // Gibt die Länge zurück oder -1
    int read(const char* path, void* data, int size) {
        lfs_file_t file;
        if (!ready || lfs_file_open(&fs,&file,path,LFS_O_RDONLY)) return -1;
        const int n=lfs_file_read(&fs,&file,data,lfs_size_t(size));
        lfs_file_close(&fs,&file);
        return n;
    }
    bool exists(const char* path) { lfs_info info; return ready && lfs_stat(&fs,path,&info)==0; }
    bool remove(const char* path) { return ready && lfs_remove(&fs,path)==0; }
    // Ein Programm samt seinen bleibenden Feldplätzen löschen
    bool removeProgram(const char* name) {
        char path[32];
        snprintf(path,sizeof path,"p/%.20s",name);
        if (!remove(path)) return false;
        snprintf(path,sizeof path,"f/%.20s",name); remove(path);
        return true;
    }
    int list(char (*names)[NameSize]) {
        lfs_dir_t dir; lfs_info info; int n=0;
        if (!ready || lfs_dir_open(&fs,&dir,"p")) return 0;
        while (n<MaxNames && lfs_dir_read(&fs,&dir,&info)>0)
            if (info.type==LFS_TYPE_REG) snprintf(names[n++],NameSize,"%.20s",info.name);
        lfs_dir_close(&fs,&dir);
        return n;                                // LittleFS sortiert selbst
    }
};
