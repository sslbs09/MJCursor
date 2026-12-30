#pragma once
#include <windows.h>
#include <wincodec.h>
#include <stdexcept>
#include <cstring>
#include <compressapi.h>
#include <vector>
// All model and texture payloads live in the executable's read-only resource table.
struct Asset {
    std::vector<BYTE> storage;
    BYTE* data=nullptr;
    DWORD size=0;
    explicit Asset(int id){
        auto resource=FindResourceW(nullptr,MAKEINTRESOURCEW(id),MAKEINTRESOURCEW(10));
        if(!resource||!(size=SizeofResource(nullptr,resource))||
           !(data=static_cast<BYTE*>(LockResource(LoadResource(nullptr,resource)))))
            throw std::runtime_error("Model resource missing");
        if(size<12||memcmp(data,"MJZ1",4))return;
        auto word=[&](){DWORD v;(*this)(&v,4);return v;};
        data+=4;size-=4;DWORD bytes=word(),n=word();
        if(bytes>48u*1024*1024||n>3)throw std::runtime_error("Invalid resource size");
        struct Layout{DWORD pos,count,stride,indices,width;};
        Layout layout[3]{};
        (*this)(layout,n*sizeof(Layout));
        storage.resize(bytes);
        DECOMPRESSOR_HANDLE codec=nullptr;
        if(!CreateDecompressor(COMPRESS_ALGORITHM_MSZIP,nullptr,&codec))throw std::runtime_error("MSZIP unavailable");
        SIZE_T got=0;
        BOOL success=Decompress(codec,data,size,storage.data(),bytes,&got);
        CloseDecompressor(codec);
        if(!success||got!=bytes)throw std::runtime_error("Corrupt compressed asset");
        data=storage.data();size=bytes;
        std::vector<BYTE> scratch;
        auto unpack=[&](size_t pos,size_t count,size_t step){
            size_t len=count*step;
            if(pos>size||len>size-pos)throw std::runtime_error("Invalid packed mesh");
            BYTE* base=data+pos;
            scratch.resize(len);memcpy(scratch.data(),base,len);
            // Work in cache-sized strips when transposing the vertex channels back.
            for(size_t first=0;first<count;first+=512)
                for(size_t c=0;c<step;c++)
                    for(size_t k=first;k<count&&k<first+512;k++)base[k*step+c]=scratch[c*count+k];
        };
        for(unsigned j=0;j<n;j++){
            auto m=layout[j];
            if((m.width!=4&&m.width!=2)||(m.stride!=52&&m.stride!=56))throw std::runtime_error("Invalid mesh stride");
            unpack(m.pos,m.count,m.stride);
            size_t offset=m.pos+size_t(m.count)*m.stride;
            unpack(offset,m.indices,m.width);
            DWORD sum=0;
            for(size_t k=0;k<m.indices;k++){
                auto p=data+offset+k*m.width;DWORD v=0;
                memcpy(&v,p,m.width);sum+=v;memcpy(p,&sum,m.width);
            }
        }
    }
    void operator()(void* out,size_t len){
        if(len>size)throw std::runtime_error("Incomplete model resource");
        memcpy(out,data,len);data+=len;size-=DWORD(len);
    }
};
