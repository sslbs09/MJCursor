#pragma once
#include "math.hx"
#include <string>
#include <vector>
#include <array>
namespace glb {
enum Mode{Auto,Human,Rigid};
enum Binding{Unbound,AutoSkin,SourceSkin};
struct Vertex{
    V pos,normal,color;
    float kind,u,v,alpha,cut;
    uint8_t bone[4]{};
    float weight[4]{1,0,0,0};
};
static_assert(sizeof(Vertex)==76);
struct Batch{unsigned start,count;int image;};
struct Skeleton{
    Binding binding=Unbound;
    std::array<V,N> rest{};
    float span=3.18f;
};
struct Model{
    Skeleton skeleton;
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;
    std::vector<Batch> batches;
    std::vector<std::vector<unsigned char>> images;
};
enum Error{Invalid,Size,Features,Texture,NoMesh,File};
Model read(const std::wstring& path,int turn=0,Mode mode=Auto);
}
