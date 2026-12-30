#include "follow.h"
#include <cstdio>
#include <cassert>
int main(){
    int pairs[Actors][Actors]={};
    int leads[Actors]={};
    int starts[Actors]={};
    int total=0,social=0,visits=0,changes=0;
    for(int seed=0;seed<100;seed++){
        Follow f;f.start(2026000+seed);++starts[f.p.actor];
        int round=0,idx=0,elapsed=0;
        for(int tick=0;tick<1200*20;tick++){
            int prev=f.p.actor;bool was=f.paired();
            f.update(.05f,740,420,96,0,0,1920,1080,false);
            ++total;++elapsed;
            if(!idx||prev!=f.p.actor){
                if(idx){++changes;assert(!was&&!f.paired()&&elapsed>=71*20);}
                elapsed=0;
                if(idx&&idx%Actors==0){assert(round==castMask);round=0;}
                assert(!(round&(1<<f.p.actor)));
                round|=1<<f.p.actor;idx++;
                ++leads[f.p.actor];
            }
            if(f.paired()){
                ++social;
                assert(f.scene&&f.visitor!=f.p.actor);
                if(!was){
                    ++visits;
                    int a=std::min(f.p.actor,f.partner()),b=std::max(f.p.actor,f.partner());
                    ++pairs[a][b];
                }
            }else assert(f.partner()==-1&&f.scene==Off);
        }
    }
    printf("100 simulated runs x 20 idle minutes, %d samples. Solo %.2f%%, pair %.2f%%, %d changes, %d visits.\n",total,100.-100.*social/total,100.*social/total,changes,visits);
    for(int a=0;a<Actors;a++){
        assert(starts[a]>0);printf("Actor %d starts %d leads %d. ",a,starts[a],leads[a]);
        for(int b=a+1;b<Actors;b++){assert(pairs[a][b]>0);printf("pair %d-%d = %d ",a,b,pairs[a][b]);}
        puts("");
    }
    assert(social>0&&social<total/6);
}
