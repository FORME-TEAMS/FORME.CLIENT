/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldframe.h"
#include <cassert>
#include <fstream>
#include <iostream>

using namespace ForMeWorldFrame;
using namespace ForMeWorldPackageIndex;
using ForMeWorldTerrain::Heightfield;
using ForMeWorldCoordinates::GlobalPosition;
constexpr std::array<std::string_view,2> names{"T0005","T0006"};
constexpr std::array<std::string_view,2> realHashes{
    "5f0cd4908a2b0ad05d57405f467dbaa43f919eb5741414750b88b1104e4a1feb",
    "79c43de6f97582faf99d1b1df683b5ae0ece6ab13bef1c69b5ee958ddb7ae6c4"};
constexpr std::string_view syntheticHash="b4e6473148f6965daf1eb2284c17956740720cbafdffca189bc883dd1f0f416b";
Index grid()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.1","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{7168,1024,1200},{7168,1024,1200},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    for(int x=5;x<=6;++x)
    {
        const double left=1024.0*x;const std::string name(names[static_cast<std::size_t>(x-5)]);
        m.tiles.push_back({name,x,0,{left,0},{1024,1024},"planned",std::nullopt});
        s.tiles.push_back({name,x,0,{left,0,left+1024,1024},"planned",std::nullopt});
    }
    auto built=Index::build(m,s);assert(built);return *built;
}
std::vector<std::byte> synthetic()
{
    std::vector<std::byte> bytes(256*256*4);
    for(std::size_t r=0;r<256;++r)for(std::size_t c=0;c<256;++c)
    {
        const auto bits=std::bit_cast<std::uint32_t>(static_cast<float>(2+double((r*c)%127)/16));
        for(unsigned b=0;b<4;++b)bytes[4*(r*256+c)+b]=static_cast<std::byte>((bits>>(8*b))&255);
    }
    return bytes;
}
std::vector<std::byte> readRaw(const char* path)
{
    std::ifstream in(path,std::ios::binary);assert(in);
    std::vector<std::byte> data(1024*1024*4);
    in.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(data.size()));
    assert(in.gcount()==static_cast<std::streamsize>(data.size())&&in.peek()==std::char_traits<char>::eof());
    return data;
}
std::size_t verifyMesh(const Controller& c,const Attachment& session,const TerrainPin& pin)
{
    const auto field=c.copyTerrainSource(session,1,pin.tile_id,pin.resolution,pin.expected_digest);
    assert(field);const auto mesh=field->mesh(1);assert(mesh);
    const auto side=pin.resolution,last=side-1;
    std::size_t checked=0;
    for(std::size_t n=0;n<4096;++n)
    {
        const auto r=(n*43+32)%last,col=(n*71+13)%last;
        const auto base=6*(r*last+col);
        for(std::size_t t=0;t<2;++t)
        {
            const auto& a=mesh->vertices[mesh->indices[base+t*3]];
            const auto& b=mesh->vertices[mesh->indices[base+t*3+1]];
            const auto& d=mesh->vertices[mesh->indices[base+t*3+2]];
            // Independent triangle plane reference from actual indexed mesh.
            const double x=(a[0]+b[0]+d[0])/3,y=(a[1]+b[1]+d[1])/3;
            const GlobalPosition v{b[0]-a[0],b[1]-a[1],b[2]-a[2]},w{d[0]-a[0],d[1]-a[1],d[2]-a[2]};
            const GlobalPosition cross{v[1]*w[2]-v[2]*w[1],v[2]*w[0]-v[0]*w[2],v[0]*w[1]-v[1]*w[0]};
            const auto length=std::hypot(cross[0],cross[1],cross[2]);
            const auto z=a[2]-(cross[0]*(x-a[0])+cross[1]*(y-a[1]))/cross[2];
            const auto hit=c.sampleTerrainSurface(session,1,pin,x,y);
            assert(hit&&hit->row==r&&hit->column==col&&hit->upper_triangle==(t==1));
            assert(hit->position[0]==x&&hit->position[1]==y&&std::abs(hit->position[2]-z)<1e-10);
            for(std::size_t aidx=0;aidx<3;++aidx)assert(std::abs(hit->normal[aidx]-cross[aidx]/length)<1e-12);
            ++checked;
        }
    }
    // Exact grid anchors and ULP neighbors of the represented interior edge.
    const std::size_t k=64;
    const auto& anchor=mesh->vertices[k*side+k];
    auto hit=c.sampleTerrainSurface(session,1,pin,anchor[0],anchor[1]);
    assert(hit&&hit->position==anchor&&hit->row==k&&hit->column==k&&!hit->upper_triangle);
    hit=c.sampleTerrainSurface(session,1,pin,std::nextafter(anchor[0],0.0),anchor[1]);
    assert(hit&&hit->column==k-1&&hit->row==k);
    hit=c.sampleTerrainSurface(session,1,pin,std::nextafter(anchor[0],std::numeric_limits<double>::infinity()),anchor[1]);
    assert(hit&&hit->column==k&&hit->row==k);
    hit=c.sampleTerrainSurface(session,1,pin,mesh->vertices.back()[0],mesh->vertices.back()[1]);
    assert(hit&&hit->position==mesh->vertices.back()&&hit->row==last-1&&hit->column==last-1&&hit->upper_triangle);
    assert(!c.sampleTerrainSurface(session,1,pin,std::nextafter(mesh->vertices.back()[0],std::numeric_limits<double>::infinity()),anchor[1]));
    assert(!c.sampleTerrainSurface(session,1,pin,anchor[0],std::numeric_limits<double>::quiet_NaN()));
    return checked;
}
int main(int argc,char** argv)
{
    assert(argc==1||argc==3);
    const auto index=grid();Controller c,other;
    auto session=c.attach("sample",index.identity(),index),foreign=other.attach("sample",index.identity(),index);
    assert(session&&foreign);
    const TerrainPin syn{names[0],syntheticHash,256};const auto raw=synthetic();
    Inputs in{{5632,512,100},{0,0},0,2000,2000,2,{}};
    assert(c.update(*session,1,in));assert(!c.sampleTerrainSurface(*session,1,syn,5120,0));
    assert(c.retainTerrainSource(*session,1,syn.tile_id,syn.resolution,syn.expected_digest,raw));
    auto bad=syn;bad.expected_digest=realHashes[0];
    assert(!c.sampleTerrainSurface(*foreign,1,syn,5120,0)&&!c.sampleTerrainSurface(*session,2,syn,5120,0));
    assert(!c.sampleTerrainSurface(*session,1,bad,5120,0));
    bad=syn;bad.resolution=512;assert(!c.sampleTerrainSurface(*session,1,bad,5120,0));
    const auto counted=verifyMesh(c,*session,syn);
    // Non-coplanar first cell (a=b=n=2, d=2+1/16): source lower triangle is flat, not bilinear.
    const auto step=1024.0/255;
    const auto lower=c.sampleTerrainSurface(*session,1,syn,5120+step/4,step/4);
    const auto upper=c.sampleTerrainSurface(*session,1,syn,5120+step*3/4,step*3/4);
    assert(lower&&upper&&!lower->upper_triangle&&upper->upper_triangle);
    assert(lower->position[2]==2&&std::abs(upper->position[2]-2.03125)<1e-12);
    assert(c.detach(*session)&&!c.sampleTerrainSurface(*session,1,syn,5120,0));
    std::cout<<"Synthetic source terrain: "<<counted<<" actual indexed triangles, nonplanar cells, owner/digest/ULP guards PASS\n";
    if(argc==1)return 0;
    session=c.attach("sample-real",index.identity(),index);assert(session&&c.update(*session,1,in));
    std::array<TerrainPin,2> pins{};std::array<std::vector<std::byte>,2> data{};
    std::size_t samples=0;
    for(std::size_t t=0;t<2;++t)
    {
        data[t]=readRaw(argv[t+1]);pins[t]={names[t],realHashes[t],1024};
        assert(c.retainTerrainSource(*session,1,pins[t].tile_id,pins[t].resolution,pins[t].expected_digest,data[t]));
        samples+=verifyMesh(c,*session,pins[t]);
    }
    assert(c.terrainSourcesShareBorder(*session,1,pins[0],pins[1],ForMeWorldTerrainLod::Edge::East));
    for(std::size_t n=0;n<=2046;++n)
    {
        const double y=n==2046?1024.0:1024.0*n/2046;
        const auto a=c.sampleTerrainSurface(*session,1,pins[0],6144,y),b=c.sampleTerrainSurface(*session,1,pins[1],6144,y);
        assert(a&&b&&a->position==b->position); // explicit pins, not implicit ownership
    }
    const auto before=c.sampleTerrainSurface(*session,1,pins[0],5600,400);assert(before);
    in={{18000,512,100},{0,0},0,22000,22000,2,{}};assert(c.update(*session,2,in));
    assert(!c.sampleTerrainSurface(*session,1,pins[0],5600,400));
    const auto after=c.sampleTerrainSurface(*session,2,pins[0],5600,400);
    assert(after&&after->position==before->position&&after->normal==before->normal);
    in={{6656,512,100},{0,0},0,0,0,1,{}};assert(c.update(*session,3,in));
    assert(!c.sampleTerrainSurface(*session,3,pins[0],5600,400));
    assert(c.sampleTerrainSurface(*session,3,pins[1],6656,512));
    assert(c.detach(*session)&&!c.sampleTerrainSurface(*session,3,pins[1],6656,512));
    std::cout<<"Exact coastal v011 source: "<<samples<<" indexed triangles, 2047 reciprocal border queries, rebase/eviction PASS\n";
}
