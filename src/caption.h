#pragma once
#include "render.h"

// Pixel-aligned monochrome glyphs from the system CJK font. No child windows, focus or audio.
struct Caption {
    static constexpr int em=192;
    std::vector<BYTE> letters;
    bool english=false;
    void language(bool en){if(en!=english){english=en;letters.clear();}}
    static int pixels(int n){return std::max(16,int(.144f*n+.5f));}
    static int span(int n){return std::max(n,(int)ceilf(pixels(n)*5.18f)+6);}
    static int band(int n){return int(ceilf(pixels(n)*1.91f))+6;}
    void prepare(){
        if(!letters.empty())return;
        HDC dc=CreateCompatibleDC(nullptr);
        BITMAPINFO info={};info.bmiHeader={sizeof(BITMAPINFOHEADER),2*em,-em,1,32,BI_RGB};
        Pixel* pixels=nullptr;
        HBITMAP bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
        HFONT font=CreateFontW(english?-85:-168,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Microsoft YaHei");
        if(!dc||!bmp||!font||!pixels){
            if(bmp)DeleteObject(bmp);
            if(font)DeleteObject(font);
            if(dc)DeleteDC(dc);
            throw std::runtime_error("Cannot allocate subtitle bitmap");
        }
        auto saved=SelectObject(dc,bmp);auto old=SelectObject(dc,font);
        memset(pixels,0,em*em*8);
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
        constexpr wchar_t words[]=L"扎口扎口";
        for(int i=0;i<2;i++){
            RECT r{i*em,0,(i+1)*em,em};
            DrawTextW(dc,english?(i?L"Kou":L"Za"):words+i,english?-1:1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_NOCLIP);
        }
        GdiFlush();
        letters.resize(2*em*em);
        for(int i=0;i<2*em*em;i++)letters[i]=BYTE(pixels[i]&255);
        SelectObject(dc,old);SelectObject(dc,saved);DeleteObject(font);DeleteObject(bmp);DeleteDC(dc);
    }
    float ink(int id,float u,float v,float sz)const{
        int k=std::clamp(int(em/sz+.5f),1,8);
        int sum=0;
        for(int j=0;j<k;j++)for(int i=0;i<k;i++){
            int x=int((u+(float(i)+.5f)/k)*em/sz);
            int y=int((v+(float(j)+.5f)/k)*em/sz);
            if(x>=0&&x<em&&y>=0&&y<em)sum+=letters[(2*y+id)*em+x];
        }
        return float(sum)/(255*k*k);
    }
    void draw(Pixel* out,int width,int n,bool below,const Phrase& phrase){
        if(phrase.caption<=0)return;
        prepare();
        float a=pixels(n),centerX=width*.5f;
        float mid=3+.78f*a;
        float centerY=below?band(n)-mid:mid;
        float edge=std::max(.9f,.045f*a),rad=.701f*a;
        constexpr V dark{.245f,.15f,.165f},paper{1,.965f,.856f},accent{.806f,.171f,.066f};
        for(int y=0;y<band(n);y++)for(int x=0;x<width;x++){
            float dx=x+.5f-centerX,dy=(y+.5f-centerY)*(below?-1:1);
            float dist=hypotf(std::max(0.f,fabsf(dx)-1.783f*a),dy)-rad;
            // Downward pointer on top, upward pointer when clamped against the work-area edge.
            float tail=std::max((fabsf(dx+.147f*a+.26f*dy)+.91f*dy-.914f*a)*.72f,.408f*a-dy);
            dist=std::min(dist,tail);
            if(dist>edge+.5f)continue;
            float alpha=phrase.caption*sat(.5f+edge-dist);
            V c=lerp(dark,paper,sat(.5f-dist));
            int id=std::clamp(int(floorf(dx/(1.052f*a)+2)),0,3);
            float left=dx-(id-1.5f)*1.052f*a;
            float power=id==phrase.active?phrase.open:0;
            float rise=power*a*.073f;
            float size=a*(1+.119f*power);
            float yLocal=y+.5f-centerY+rise-.018f*a;
            if(power>0){
                float glow=sat(.5f+.529f*a-hypotf(left,yLocal));
                c=lerp(c,V{1,.812f,.472f},power*glow);
            }
            if(fabsf(left)<=size*.5f+.5f&&fabsf(yLocal)<=size*.5f+.5f){
                float g=ink(id%2,left+size*.5f-.5f,yLocal+size*.5f-.5f,size);
                c=lerp(c,lerp(dark,accent,ramp(power*1.8f)),g);
            }
            auto channel=[&](float val){return uint32_t(lroundf(255*alpha*sat(val)));};
            out[y*width+x]=(channel(1)<<24)|(channel(c.x)<<16)|(channel(c.y)<<8)|channel(c.z);
        }
    }
};
