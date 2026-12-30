#pragma once
#include "motion.h"
#include <random>
#include <array>
namespace spider {
#include "spider/follow.h"
}

enum Skit{Off,Pass,Block,Tease,Fight,LaughPair,Terrace,Shows};
constexpr float showLength[]={0,5.94f,6.37f,7.14f,6.96f,5.95f,terraceLength};
inline bool member(int actor){return actor>=0&&actor<Actors;}
inline bool compatible(int who,int other,int skit){
    if(!member(who)||!member(other)||other==who)return false;
    const int a=std::min(who,other),b=std::max(who,other);
    return skit==Pass||skit==LaughPair||(skit==Block&&a==Titan&&b==Iron)
         ||((skit==Tease||skit==Terrace)&&a==Raccoon&&b==Titan)||(skit==Fight&&a==Spider&&b==Joker);
}
inline int repertoire(int actor){return specialRig(actor)?5:Chatter;}
inline bool hasAction(int actor,int id){
    return member(actor)&&((id>=None&&id<repertoire(actor))||id==SixSeven||id==Laugh||(id==Signature&&!specialRig(actor)));
}
inline float actionTime(int actor,Act a){
    if(a==SixSeven||a==Laugh)return duration[a];
    constexpr float legacy[2][5]={{0,1.93f,.73f,1.04f,.87f},{0,1.83f,1.65f,1.26f,1.02f}};
    return specialRig(actor)?legacy[actor-Spider][a]:duration[a];
}
// A new shuffle cannot start with the actor just seen.
struct Deck {
    std::array<int,Actors> ids{};
    int left=0;
    int take(std::mt19937& rng,int exclude,int last){
        if(!left){
            for(int i=0;i<Actors;i++)if(i!=exclude)ids[left++]=i;
            std::shuffle(ids.begin(),ids.begin()+left,rng);
            if(ids[left-1]==last)std::swap(ids[left-1],ids[std::uniform_int_distribution<int>(0,left-2)(rng)]);
        }
        return ids[--left];
    }
};
