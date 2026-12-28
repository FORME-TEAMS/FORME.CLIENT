/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcitydetails.h"

namespace ForMeWorldPedestrianProjection
{
namespace Mass=ForMeWorldCityProjection;
namespace Details=ForMeWorldCityDetails;
using Mass::GlobalPosition;
using Mass::RenderPosition;
using Mass::Snapshot;
using Mass::Rect;
using Mass::Triangle;
constexpr std::size_t PIECES=25,MAX_VERTICES=100000,MAX_TRIANGLES=150000,MAX_PIECE_VERTICES=65535;
constexpr std::string_view PREFIX="FORME-PED-T0403-";
struct Piece
{
    std::string_view id,kind;
    Rect bounds;
    double building_clearance,draft_exclusion_clearance;
    std::span<const std::string_view> routes,neighbours;
    std::string_view destination_parent_instance_id;
    std::optional<double> facade_standoff;
    std::array<std::size_t,2> grid_shape; // nx,ny
    double max_grade,max_interpolation_error,xy_area;
    std::span<const GlobalPosition> vertices;
    std::span<const Triangle> triangles;
};
struct Source
{
    int schema_version;
    std::string_view classification,world_id,tile_id,coordinate_system,provenance;
    double terrain_visual_offset;
    std::size_t piece_count,vertex_count,triangle_count,shared_edge_count,shared_edge_vertex_comparisons;
    double xy_area,max_grade,max_interpolation_error;
    std::string_view source_spec_sha256,source_mass_sha256,source_details_sha256,source_inventory_sha256,terrain_sha256;
    std::span<const Piece> pieces;
};
struct Mesh
{
    std::string id,kind,destination_parent_instance_id;
    std::vector<std::string> routes,neighbours;
    Rect global_bounds{},local_bounds{};
    std::array<std::size_t,2> grid_shape{};
    std::vector<RenderPosition> positions;
    std::vector<std::array<float,2>> tile_uv_m;
    std::vector<std::uint16_t> indices;
};
struct Packet
{
    Mass::Packet binding; // frame metadata only
    std::vector<Mesh> pieces;
    static constexpr bool runtimeReady() { return false; }
};
namespace Detail
{
inline bool close(double a,double b)
{
    return std::isfinite(a) && std::isfinite(b) && std::abs(a-b)<=std::max(1e-9,std::abs(b)*1e-12);
}
inline bool interior(const Rect& b)
{
    for (double v:b) if (!std::isfinite(v)) return false;
    return Mass::BOUNDS[0]<b[0] && b[0]<b[2] && b[2]<Mass::BOUNDS[2] &&
        Mass::BOUNDS[1]<b[1] && b[1]<b[3] && b[3]<Mass::BOUNDS[3];
}
inline bool overlap(const Rect& a,const Rect& b)
{
    return std::min(a[2],b[2])>std::max(a[0],b[0]) && std::min(a[3],b[3])>std::max(a[1],b[1]);
}
inline double clearance(const Rect& a,const Rect& b)
{
    return std::hypot(std::max({0.,a[0]-b[2],b[0]-a[2]}),std::max({0.,a[1]-b[3],b[1]-a[3]}));
}
struct Edge { std::size_t axis;double fixed,low,high; };
inline std::optional<Edge> shared(const Rect& a,const Rect& b)
{
    for (std::size_t axis=0;axis<2;++axis)
    {
        const auto fixed=1-axis;
        if (a[fixed+2]!=b[fixed] && b[fixed+2]!=a[fixed]) continue;
        const double lo=std::max(a[axis],b[axis]),hi=std::min(a[axis+2],b[axis+2]);
        if (lo<hi) return Edge{axis,std::max(a[fixed],b[fixed]),lo,hi};
    }
    return std::nullopt;
}
inline bool route(std::string_view r) { return r=="H01" || r=="H02" || r=="V01" || r=="V02"; }
inline bool identity(const Piece& p,const Details::Source& parent)
{
    if (!p.id.starts_with(PREFIX) || p.id.size()>PREFIX.size()+7) return false;
    const auto suffix=p.id.substr(PREFIX.size());
    if (p.kind=="junction")
        return p.routes.size()==2 && route(p.routes[0]) && route(p.routes[1]) && p.routes[0][0]=='H' && p.routes[1][0]=='V' &&
            suffix==std::string(p.routes[0])+"-"+std::string(p.routes[1]) && !p.facade_standoff && p.destination_parent_instance_id.empty();
    if (p.kind=="promenade")
        return p.routes.size()==1 && route(p.routes[0]) && suffix.size()==6 && suffix.substr(0,3)==p.routes[0] &&
            suffix[3]=='-' && suffix[4]=='0' && suffix[5]>='1' && suffix[5]<='3' && !p.facade_standoff && p.destination_parent_instance_id.empty();
    if (p.kind!="approach" || suffix.size()!=7 || !suffix.starts_with("APP-") || p.routes.size()!=1 ||
        (p.routes[0]!="H01" && p.routes[0]!="H02") || !p.facade_standoff || !std::isfinite(*p.facade_standoff) ||
        *p.facade_standoff<2 || *p.facade_standoff>8) return false;
    const auto key=suffix.substr(4);
    if (key.size()!=3 || key.substr(0,2)!="B0" || key[2]<'1' || key[2]>'9') return false;
    for (const auto& g:parent.buildings)
        if (g.key==key && g.parent_instance_id==p.destination_parent_instance_id)
            return close(clearance(p.bounds,g.expanded_bounds),*p.facade_standoff) &&
                close((p.bounds[0]+p.bounds[2])/2,(g.expanded_bounds[0]+g.expanded_bounds[2])/2);
    return false;
}
inline std::vector<double> axisPoints(double low,double high,const std::set<double>& extras,double origin)
{
    std::set<double> values{low,high};
    for (double x:extras) if (low<x && x<high) values.insert(x);
    const int first=static_cast<int>(std::floor((low-origin)*1023/1024))+1;
    const int end=static_cast<int>(std::ceil((high-origin)*1023/1024));
    for (int i=first;i<end;++i)
    {
        const double x=origin+static_cast<double>(i)*1024/1023;
        if (low<x && x<high) values.insert(x);
    }
    return {values.begin(),values.end()};
}
inline std::vector<std::size_t> edgeIndices(const Piece& p,const Edge& e)
{
    std::vector<std::size_t> result;
    for (std::size_t i=0;i<p.vertices.size();++i)
    {
        const auto& v=p.vertices[i];
        if (v[1-e.axis]==e.fixed && e.low<=v[e.axis] && v[e.axis]<=e.high) result.push_back(i);
    }
    return result;
}
inline std::optional<Mesh> projectPiece(const Piece& p,const Snapshot& frame,const std::set<double>& xs,
    const std::set<double>& ys,double offset)
{
    if (!interior(p.bounds) || !std::isfinite(offset) || offset<0 || offset>.1) return std::nullopt;
    const auto xx=axisPoints(p.bounds[0],p.bounds[2],xs,Mass::BOUNDS[0]);
    const auto yy=axisPoints(p.bounds[1],p.bounds[3],ys,Mass::BOUNDS[1]);
    const auto nx=xx.size(),ny=yy.size();
    if (nx<2 || ny<2 || nx>MAX_PIECE_VERTICES/ny || p.grid_shape!=std::array<std::size_t,2>{nx,ny} ||
        p.vertices.size()!=nx*ny || p.triangles.size()!=2*(nx-1)*(ny-1)) return std::nullopt;
    Mesh out{std::string(p.id),std::string(p.kind),std::string(p.destination_parent_instance_id),{},{},p.bounds,{},p.grid_shape,{},{},{}};
    for (auto r:p.routes) out.routes.emplace_back(r);
    for (auto peer:p.neighbours) out.neighbours.emplace_back(peer);
    out.positions.reserve(p.vertices.size());out.tile_uv_m.reserve(p.vertices.size());out.indices.reserve(3*p.triangles.size());
    for (std::size_t y=0;y<ny;++y) for (std::size_t x=0;x<nx;++x)
    {
        const auto& v=p.vertices[y*nx+x];
        if (v[0]!=xx[x] || v[1]!=yy[y] || !std::isfinite(v[2]) || v[2]<offset || v[2]>1200+offset) return std::nullopt;
        const auto local=ForMeWorldCoordinates::toRenderLocal(v,frame.origin.render_origin);
        if (!local) return std::nullopt;
        const std::array<float,2> uv{static_cast<float>(v[0]-Mass::BOUNDS[0]),static_cast<float>(v[1]-Mass::BOUNDS[1])};
        if ((x && ((*local)[0]<=out.positions.back()[0] || uv[0]<=out.tile_uv_m.back()[0])) ||
            (y && ((*local)[1]<=out.positions[(y-1)*nx+x][1] || uv[1]<=out.tile_uv_m[(y-1)*nx+x][1]))) return std::nullopt;
        out.positions.push_back(*local);out.tile_uv_m.push_back(uv);
    }
    double grade=0,error=0;std::size_t cursor=0;
    for (std::size_t y=0;y+1<ny;++y) for (std::size_t x=0;x+1<nx;++x)
    {
        const auto a=static_cast<std::uint32_t>(y*nx+x),b=a+1,c=a+static_cast<std::uint32_t>(nx),d=c+1;
        if (p.triangles[cursor++]!=Triangle{a,b,d} || p.triangles[cursor++]!=Triangle{a,d,c}) return std::nullopt;
        for (auto k:{a,b,d,a,d,c}) out.indices.push_back(static_cast<std::uint16_t>(k));
        const double za=p.vertices[a][2],zb=p.vertices[b][2],zc=p.vertices[c][2],zd=p.vertices[d][2];
        const double dx=xx[x+1]-xx[x],dy=yy[y+1]-yy[y];
        grade=std::max({grade,100*std::hypot((zb-za)/dx,(zd-zb)/dy),100*std::hypot((zd-zc)/dx,(zc-za)/dy)});
        error=std::max(error,std::abs(za+zd-zb-zc)/4);
    }
    if (!close(p.xy_area,(p.bounds[2]-p.bounds[0])*(p.bounds[3]-p.bounds[1])) || !close(p.max_grade,grade) ||
        !close(p.max_interpolation_error,error)) return std::nullopt;
    out.local_bounds={out.positions.front()[0],out.positions.front()[1],out.positions.back()[0],out.positions.back()[1]};
    return out;
}
}
inline bool matchesFrame(const Packet& packet,const Snapshot& frame)
{
    return packet.pieces.size()==PIECES && Mass::matchesFrame(packet.binding,frame);
}
// Declared digest text and source geometry checks only. No raw terrain/exclusion
// data verification, walkability, destination doors, collision, GL or IO.
inline std::optional<Packet> project(const Mass::City& mass,const Details::Source& parent,const Source& source,
    std::string_view expected_mass_digest,std::string_view expected_details_digest,const Snapshot& frame)
{
    if (source.schema_version!=1 || source.classification!="draft-city-pedestrian-source-geometry" ||
        source.world_id!=Mass::WORLD || source.tile_id!=Mass::TILE || source.coordinate_system!="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP" ||
        source.provenance!="Original FORME pedestrian source geometry; no external assets." ||
        !std::isfinite(source.terrain_visual_offset) || source.terrain_visual_offset<0 || source.terrain_visual_offset>.1 ||
        source.piece_count!=PIECES || source.pieces.size()!=PIECES || source.vertex_count>MAX_VERTICES || source.triangle_count>MAX_TRIANGLES ||
        source.shared_edge_count>PIECES*(PIECES-1)/2 || source.shared_edge_vertex_comparisons>MAX_VERTICES*PIECES ||
        !Mass::Detail::digest(expected_mass_digest) || !Mass::Detail::digest(expected_details_digest) ||
        source.source_mass_sha256!=expected_mass_digest || source.source_details_sha256!=expected_details_digest ||
        !Mass::Detail::digest(source.source_spec_sha256) || source.source_inventory_sha256!=parent.source_inventory_sha256 ||
        source.terrain_sha256!=parent.terrain_sha256 || parent.buildings.size()!=9) return std::nullopt;
    auto geometry=Details::project(mass,parent,expected_mass_digest,frame);
    if (!geometry) return std::nullopt;
    Packet out{std::move(geometry->mass),{}};out.binding.buildings.clear();out.pieces.reserve(PIECES);
    std::set<double> xs,ys;
    std::size_t nv=0,nt=0;double area=0,grade=0,error=0;
    for (std::size_t i=0;i<PIECES;++i)
    {
        const auto& p=source.pieces[i];
        if (!Detail::interior(p.bounds) || !Detail::identity(p,parent) || (i && source.pieces[i-1].id>=p.id) ||
            p.neighbours.size()>PIECES-1 || p.vertices.size()>MAX_PIECE_VERTICES || p.vertices.size()>MAX_VERTICES-nv ||
            p.triangles.size()>MAX_TRIANGLES-nt || !std::isfinite(p.draft_exclusion_clearance) || p.draft_exclusion_clearance<=0 ||
            !std::isfinite(p.building_clearance) || p.building_clearance<=0 || !std::isfinite(p.xy_area) || p.xy_area<=0 ||
            !std::isfinite(p.max_grade) || p.max_grade<0 || !std::isfinite(p.max_interpolation_error) || p.max_interpolation_error<0) return std::nullopt;
        for (auto peer:p.neighbours) if (!peer.starts_with(PREFIX) || peer.size()>PREFIX.size()+7) return std::nullopt;
        double clearance=std::numeric_limits<double>::infinity();
        for (const auto& g:parent.buildings) clearance=std::min(clearance,Detail::clearance(p.bounds,g.expanded_bounds));
        if (!(clearance>0) || !Detail::close(clearance,p.building_clearance)) return std::nullopt;
        for (std::size_t j=0;j<i;++j) if (Detail::overlap(p.bounds,source.pieces[j].bounds)) return std::nullopt;
        xs.insert(p.bounds[0]);xs.insert(p.bounds[2]);ys.insert(p.bounds[1]);ys.insert(p.bounds[3]);
        nv+=p.vertices.size();nt+=p.triangles.size();area+=p.xy_area;grade=std::max(grade,p.max_grade);error=std::max(error,p.max_interpolation_error);
    }
    if (nv!=source.vertex_count || nt!=source.triangle_count || !Detail::close(area,source.xy_area) ||
        !Detail::close(grade,source.max_grade) || !Detail::close(error,source.max_interpolation_error)) return std::nullopt;
    for (const auto& p:source.pieces)
    {
        auto mesh=Detail::projectPiece(p,frame,xs,ys,source.terrain_visual_offset);
        if (!mesh) return std::nullopt;
        for (const auto& g:geometry->groups)
            if (!Mass::Detail::separated(mesh->local_bounds,g.local_expanded_bounds)) return std::nullopt;
        out.pieces.push_back(std::move(*mesh));
    }
    std::array<std::vector<std::size_t>,PIECES> links;
    std::size_t seams=0,comparisons=0;
    for (std::size_t i=0;i<PIECES;++i)
        for (std::size_t j=i+1;j<PIECES;++j)
        {
            const auto& a=source.pieces[i];const auto& b=source.pieces[j];const auto& x=out.pieces[i];const auto& y=out.pieces[j];
            const auto edge=Detail::shared(a.bounds,b.bounds),local=Detail::shared(x.local_bounds,y.local_bounds);
            if (Detail::overlap(x.local_bounds,y.local_bounds) || bool(edge)!=bool(local) || (edge && edge->axis!=local->axis)) return std::nullopt;
            if (!edge) continue;
            const auto ia=Detail::edgeIndices(a,*edge),ib=Detail::edgeIndices(b,*edge);
            if (ia.size()<2 || ia.size()!=ib.size() || a.vertices[ia.front()][edge->axis]!=edge->low ||
                a.vertices[ia.back()][edge->axis]!=edge->high) return std::nullopt;
            for (std::size_t k=0;k<ia.size();++k)
                if (a.vertices[ia[k]]!=b.vertices[ib[k]] || x.positions[ia[k]]!=y.positions[ib[k]] || x.tile_uv_m[ia[k]]!=y.tile_uv_m[ib[k]])
                    return std::nullopt;
            links[i].push_back(j);links[j].push_back(i);++seams;comparisons+=ia.size();
        }
    for (std::size_t i=0;i<PIECES;++i)
    {
        const auto& p=source.pieces[i];const auto& peers=links[i];
        if (p.neighbours.size()!=peers.size()) return std::nullopt;
        for (std::size_t j=0;j<peers.size();++j) if (p.neighbours[j]!=source.pieces[peers[j]].id) return std::nullopt;
        if (p.kind=="approach")
        {
            if (peers.size()!=1) return std::nullopt;
            const auto& other=source.pieces[peers[0]];
            if (other.kind=="approach" || std::find(other.routes.begin(),other.routes.end(),p.routes[0])==other.routes.end()) return std::nullopt;
        }
    }
    std::array<bool,PIECES> seen{};std::vector<std::size_t> queue{0};seen[0]=true;
    for (std::size_t i=0;i<queue.size();++i) for (auto j:links[queue[i]]) if (!seen[j]) {seen[j]=true;queue.push_back(j);}
    if (queue.size()!=PIECES || seams!=source.shared_edge_count || comparisons!=source.shared_edge_vertex_comparisons) return std::nullopt;
    return out;
}
}
