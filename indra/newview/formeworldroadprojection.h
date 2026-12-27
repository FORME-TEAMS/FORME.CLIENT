/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldterrainprojection.h"

namespace ForMeWorldRoadProjection
{
using ForMeWorldCoordinates::GlobalPosition;
using ForMeWorldCoordinates::RenderPosition;
using ForMeWorldFrame::Snapshot;
using ForMeWorldPackageIndex::Pair;
using ForMeWorldPackageIndex::IndexIdentity;
using ForMeWorldOrigin::Attachment;
constexpr std::size_t MAX_STATIONS=32767; // two source vertices per station; U16 indices
constexpr double TILE_METRES=ForMeWorldTerrain::TILE_METRES;
constexpr double WORLD_XY_LIMIT=TILE_METRES*100;
constexpr double MAX_SECTION_XY_SPAN=128; // conservative source profile bound, not a lane width
constexpr double MAX_ABS_Z=1000000,MAX_CHAINAGE=10000000;
struct Vertex
{
    GlobalPosition position;
    Pair uv; // U across strip, V global source chainage in metres
};
using Triangle=std::array<std::uint32_t,3>;
struct Strip
{
    int schema_version;
    std::string_view road_id,classification,coordinate_system,uv_convention;
    std::span<const Vertex> vertices;
    std::span<const Triangle> triangles;
};
enum class SurfaceKind { Ribbon, LeftShoulder, RightShoulder };
struct Packet
{
    IndexIdentity identity;
    Attachment attachment;
    std::uint64_t frame_sequence=0,origin_generation=0;
    GlobalPosition render_origin{};
    std::string road_id;
    std::size_t first_section=0,section_count=0;
    std::vector<std::string> required_tiles;
    std::vector<RenderPosition> positions;
    std::vector<std::array<float,2>> uv;
    std::vector<std::uint16_t> indices;
    SurfaceKind surface=SurfaceKind::Ribbon;
    // Nonempty only for the explicit source-basis builders, in position order.
    std::vector<std::array<float,3>> normals{};
    std::vector<std::array<float,4>> tangents{};
    static constexpr bool runtimeReady() { return false; }
};
namespace Detail
{
inline bool validRoadId(std::string_view id)
{
    if (!id.starts_with("ROAD-") || id.size()<=5 || id.size()>64) return false;
    for (char c:id)
        if (!ForMeWorldPackageIndex::asciiUpper(c) && !ForMeWorldPackageIndex::asciiDigit(c) && c!='-')
            return false;
    return true;
}
template<class Position>
inline bool positive(const Position& a,const Position& b,const Position& c)
{
    const double area=(static_cast<double>(b[0])-a[0])*(static_cast<double>(c[1])-a[1])-
        (static_cast<double>(b[1])-a[1])*(static_cast<double>(c[0])-a[0]);
    return std::isfinite(area) && area>0;
}
inline std::string tileId(int x,int y)
{
    std::string result="T0000";
    result[1]=static_cast<char>('0'+y/10);result[2]=static_cast<char>('0'+y%10);
    result[3]=static_cast<char>('0'+x/10);result[4]=static_cast<char>('0'+x%10);
    return result;
}
inline ForMeWorldPackageIndex::Rect sectionBounds(std::span<const Vertex> vertices,std::size_t section)
{
    const auto& p=vertices[2*section].position;
    ForMeWorldPackageIndex::Rect bounds{p[0],p[1],p[0],p[1]};
    for (std::size_t i=2*section+1;i<2*section+4;++i)
    {
        const auto& q=vertices[i].position;
        bounds[0]=std::min(bounds[0],q[0]);bounds[1]=std::min(bounds[1],q[1]);
        bounds[2]=std::max(bounds[2],q[0]);bounds[3]=std::max(bounds[3],q[1]);
    }
    return bounds;
}
inline bool validSurface(std::span<const Vertex> vertices,std::span<const Triangle> triangles)
{
    if (vertices.size()<4 || vertices.size()>2*MAX_STATIONS || vertices.size()%2 ||
        triangles.size()!=vertices.size()-2) return false;
    const auto stations=vertices.size()/2;
    double previous=-1;
    for (std::size_t i=0;i<stations;++i)
    {
        const auto& a=vertices[2*i]; const auto& b=vertices[2*i+1];
        const double chainage=a.uv[1];
        if (!std::isfinite(chainage) || chainage<0 || chainage>MAX_CHAINAGE ||
            (i==0 && chainage!=0) || chainage<=previous || a.uv[0]!=0 || b.uv[0]!=1 ||
            b.uv[1]!=chainage) return false;
        previous=chainage;
        for (const auto* v:{&a,&b})
        {
            const auto& p=v->position;
            for (double value:p) if (!std::isfinite(value)) return false;
            if (p[0]<0 || p[1]<0 || p[0]>=WORLD_XY_LIMIT || p[1]>=WORLD_XY_LIMIT ||
                std::abs(p[2])>MAX_ABS_Z) return false;
        }
    }
    for (std::size_t i=0;i<stations-1;++i)
    {
        const auto n=static_cast<std::uint32_t>(2*i);
        if (triangles[2*i]!=Triangle{n,n+1,n+2} ||
            triangles[2*i+1]!=Triangle{n+1,n+3,n+2}) return false;
        const auto& a=vertices[n].position;const auto& b=vertices[n+1].position;
        const auto& c=vertices[n+2].position;const auto& d=vertices[n+3].position;
        if (!Detail::positive(a,b,c) || !Detail::positive(b,d,c)) return false;
        const auto bounds=Detail::sectionBounds(vertices,i);
        if (bounds[2]-bounds[0]>MAX_SECTION_XY_SPAN || bounds[3]-bounds[1]>MAX_SECTION_XY_SPAN)
            return false;
    }
    return true;
}
}
inline bool valid(const Strip& strip)
{
    if (strip.schema_version!=1 || !Detail::validRoadId(strip.road_id) ||
        strip.classification!="draft-road-ribbon-source-geometry" ||
        strip.coordinate_system!="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP" ||
        strip.uv_convention!="U 0 left / 1 right; V horizontal chainage metres" ) return false;
    return Detail::validSurface(strip.vertices,strip.triangles);
}
inline bool matchesFrame(const Packet& packet,const Snapshot& frame)
{
    if (packet.required_tiles.empty() || packet.required_tiles.size()>ForMeWorldPackageIndex::MAX_TILES ||
        packet.identity!=frame.identity || packet.attachment!=frame.origin.attachment ||
        packet.frame_sequence!=frame.origin.frame_sequence || packet.origin_generation!=frame.origin.origin_generation ||
        packet.render_origin!=frame.origin.render_origin) return false;
    for (const auto& id:packet.required_tiles)
        if (!ForMeWorldTerrainProjection::selectedTile(frame,id)) return false;
    return true;
}

// Source-only explicit contiguous interval. Whole supplied ribbon is validated,
// not just the chosen interval. A section's complete XY AABB is covered by
// selected 1024m profile tiles (inclusive max coordinate; exact outer world
// limit excluded). No implicit clipping, discovery, geometry activation or IO.
namespace Detail
{
// Source-space local neighborhood, using the canonical topology of the whole
// validated surface. Each chosen vertex uses incident triangles from both
// adjacent sections (where present), even outside the requested interval.
inline GlobalPosition subtract(const GlobalPosition& a,const GlobalPosition& b)
{
    return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};
}
inline GlobalPosition cross(const GlobalPosition& a,const GlobalPosition& b)
{
    return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
}
inline double dot(const GlobalPosition& a,const GlobalPosition& b)
{
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
}
inline double length(const GlobalPosition& a)
{
    return std::hypot(a[0],a[1],a[2]);
}
inline std::optional<GlobalPosition> unit(const GlobalPosition& a)
{
    const double n=length(a);
    if (!std::isfinite(n) || n<=0) return std::nullopt;
    return GlobalPosition{a[0]/n,a[1]/n,a[2]/n};
}
struct Basis
{
    std::array<float,3> normal;
    std::array<float,4> tangent;
};
inline std::optional<Basis> sourceBasis(std::span<const Vertex> vertices,std::size_t vertex)
{
    const std::size_t station=vertex/2,total=vertices.size()/2;
    GlobalPosition normal_sum{},forward_sum{};
    for (std::size_t section=station?station-1:0;section<=station && section+1<total;++section)
    {
        const auto n=2*section;
        const std::array<std::array<std::size_t,3>,2> faces{{{n,n+1,n+2},{n+1,n+3,n+2}}};
        for (std::size_t f=0;f<faces.size();++f)
        {
            const auto& face=faces[f];
            if (std::find(face.begin(),face.end(),vertex)==face.end()) continue;
            const auto area=cross(subtract(vertices[face[1]].position,vertices[face[0]].position),
                                  subtract(vertices[face[2]].position,vertices[face[0]].position));
            const double weight=length(area);
            if (!std::isfinite(weight) || weight<=0 || area[2]<=0) return std::nullopt;
            // Each canonical face contains one longitudinal edge at fixed U.
            // Increasing-V chord, without dividing by tiny chainage deltas.
            const auto forward=unit(subtract(vertices[n+2+f].position,vertices[n+f].position));
            if (!forward) return std::nullopt;
            for (std::size_t i=0;i<3;++i)
            {
                normal_sum[i]+=area[i];
                forward_sum[i]+=(*forward)[i]*weight;
            }
        }
    }
    const auto normal=unit(normal_sum);
    const auto future=unit(forward_sum);
    const auto chord=unit(subtract(vertices[2*station+1].position,vertices[2*station].position));
    if (!normal || !future || !chord) return std::nullopt;
    const double along_normal=dot(*normal,*chord);
    GlobalPosition orthogonal{};
    for (std::size_t i=0;i<3;++i) orthogonal[i]=(*chord)[i]-along_normal*(*normal)[i];
    // Near-parallel normal and U chord are ill-conditioned for shading.
    if (length(orthogonal)<=1e-10) return std::nullopt;
    const auto tangent=unit(orthogonal);
    if (!tangent) return std::nullopt;
    const Basis basis{{static_cast<float>((*normal)[0]),static_cast<float>((*normal)[1]),
        static_cast<float>((*normal)[2])},{static_cast<float>((*tangent)[0]),
        static_cast<float>((*tangent)[1]),static_cast<float>((*tangent)[2]),1.f}};
    // Validate the actual narrowed basis. Handedness agrees with the native
    // convention cross(N,T)*w; require the positive bitangent to point toward
    // the area-weighted increasing-V chord. This is authored, not MikkTSpace.
    const GlobalPosition n{basis.normal[0],basis.normal[1],basis.normal[2]};
    const GlobalPosition t{basis.tangent[0],basis.tangent[1],basis.tangent[2]};
    const auto bitangent=cross(n,t);
    if (!std::isfinite(length(n)) || !std::isfinite(length(t)) || !std::isfinite(length(bitangent)) ||
        std::abs(length(n)-1)>1e-6 || std::abs(length(t)-1)>1e-6 ||
        std::abs(length(bitangent)-1)>2e-6 || std::abs(dot(n,t))>1e-6 ||
        n[2]<=0 || dot(t,*chord)<=0 || dot(bitangent,*future)<=0) return std::nullopt;
    return basis;
}
// Private-by-convention common conversion: callers must validate geometry first.
inline std::optional<Packet> projectSurface(std::string_view road_id,SurfaceKind surface,
    std::span<const Vertex> vertices,const Snapshot& frame,std::size_t first_section,std::size_t section_count,
    bool include_basis=false)
{
    const auto total=vertices.size()/2-1;
    if (first_section>=total || section_count==0 || section_count>total-first_section)
        return std::nullopt;
    const auto end=first_section+section_count;
    std::set<std::string> required;
    for (std::size_t i=first_section;i<end;++i)
    {
        const auto b=Detail::sectionBounds(vertices,i);
        const int x0=static_cast<int>(b[0]/TILE_METRES),x1=static_cast<int>(b[2]/TILE_METRES);
        const int y0=static_cast<int>(b[1]/TILE_METRES),y1=static_cast<int>(b[3]/TILE_METRES);
        for (int y=y0;y<=y1;++y)
            for (int x=x0;x<=x1;++x) required.insert(Detail::tileId(x,y));
    }
    Packet result;
    result.identity=frame.identity;result.attachment=frame.origin.attachment;
    result.frame_sequence=frame.origin.frame_sequence;result.origin_generation=frame.origin.origin_generation;
    result.render_origin=frame.origin.render_origin;
    result.road_id=road_id;result.surface=surface;result.first_section=first_section;result.section_count=section_count;
    result.required_tiles.assign(required.begin(),required.end());
    if (!matchesFrame(result,frame)) return std::nullopt;
    result.positions.reserve(2*(section_count+1));result.uv.reserve(2*(section_count+1));
    result.indices.reserve(6*section_count);
    if (include_basis)
    {
        result.normals.reserve(2*(section_count+1));result.tangents.reserve(2*(section_count+1));
    }
    for (std::size_t i=2*first_section;i<2*(end+1);++i)
    {
        const auto& v=vertices[i];
        const auto local=ForMeWorldCoordinates::toRenderLocal(v.position,frame.origin.render_origin);
        if (!local) return std::nullopt;
        const float u=static_cast<float>(v.uv[0]),chainage=static_cast<float>(v.uv[1]);
        if (!std::isfinite(u) || !std::isfinite(chainage) ||
            (i%2==0 && i!=2*first_section && chainage<=result.uv.back()[1])) return std::nullopt;
        result.positions.push_back(*local);result.uv.push_back({u,chainage});
        if (include_basis)
        {
            const auto basis=sourceBasis(vertices,i);
            if (!basis) return std::nullopt;
            result.normals.push_back(basis->normal);result.tangents.push_back(basis->tangent);
        }
    }
    for (std::size_t i=0;i<section_count;++i)
    {
        const auto n=static_cast<std::uint16_t>(2*i);
        if (!Detail::positive(result.positions[n],result.positions[n+1],result.positions[n+2]) ||
            !Detail::positive(result.positions[n+1],result.positions[n+3],result.positions[n+2]))
            return std::nullopt;
        const auto b=static_cast<std::uint16_t>(n+1),c=static_cast<std::uint16_t>(n+2),d=static_cast<std::uint16_t>(n+3);
        result.indices.insert(result.indices.end(),{n,b,c,b,d,c});
    }
    return result;
}
}

// Source-specific public admission; no fabricated ribbon metadata for shoulders.
inline std::optional<Packet> project(const Strip& strip,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count)
{
    if (!valid(strip)) return std::nullopt;
    return Detail::projectSurface(strip.road_id,SurfaceKind::Ribbon,strip.vertices,frame,first_section,section_count);
}

// Explicit additional source shading attributes; prior project() unchanged.
inline std::optional<Packet> projectAttributed(const Strip& strip,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count)
{
    if (!valid(strip)) return std::nullopt;
    return Detail::projectSurface(strip.road_id,SurfaceKind::Ribbon,strip.vertices,frame,first_section,section_count,true);
}

enum class ShoulderRole { RoadInner, TerrainOuter };
struct ShoulderVertex
{
    GlobalPosition position;
    double chainage_m;
    ShoulderRole role;
    std::optional<std::uint32_t> road_vertex_index;
    std::optional<std::string_view> tile_id;
    std::optional<double> design_offset_m;
};
struct ShoulderSide
{
    std::span<const ShoulderVertex> vertices;
    std::span<const Triangle> triangles;
};
struct Shoulders
{
    int schema_version;
    std::string_view road_id,classification,coordinate_system,source_strip_sha256;
    double nominal_shoulder_width_m,authoring_max_offset_m,max_abs_design_offset_m;
    std::size_t station_count;
    ShoulderSide left,right;
};
struct ShoulderPackets
{
    Packet left,right;
};
namespace Detail
{
inline bool validDigest(std::string_view sha)
{
    if (sha.size()!=64) return false;
    for (char c:sha)
        if (!ForMeWorldPackageIndex::asciiDigit(c) && !(c>='a' && c<='f')) return false;
    return true;
}
inline double crossXY(const GlobalPosition& a,const GlobalPosition& b,const GlobalPosition& c)
{
    return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);
}
constexpr double SHOULDER_EPS_AREA=1e-7; // OAR source producer
inline bool convexShoulder(std::span<const Vertex> vertices)
{
    for (std::size_t i=0;i<vertices.size()/2-1;++i)
    {
        const auto n=2*i;
        const std::array<GlobalPosition,4> corners{vertices[n].position,vertices[n+1].position,
            vertices[n+3].position,vertices[n+2].position};
        for (std::size_t k=0;k<4;++k)
            if (crossXY(corners[k],corners[(k+1)%4],corners[(k+2)%4])<=SHOULDER_EPS_AREA)
                return false;
        if (crossXY(corners[0],corners[1],corners[3])/2<=SHOULDER_EPS_AREA ||
            crossXY(corners[1],corners[2],corners[3])/2<=SHOULDER_EPS_AREA) return false;
    }
    return true;
}
inline bool crossSection(const GlobalPosition& outer_left,const GlobalPosition& inner_left,
    const GlobalPosition& inner_right,const GlobalPosition& outer_right)
{
    const double dx=outer_right[0]-outer_left[0],dy=outer_right[1]-outer_left[1];
    const double length=std::hypot(dx,dy);
    if (!std::isfinite(length) || length<=1e-9) return false;
    if (std::abs(crossXY(outer_left,outer_right,inner_left))>SHOULDER_EPS_AREA ||
        std::abs(crossXY(outer_left,outer_right,inner_right))>SHOULDER_EPS_AREA) return false;
    const auto fraction=[&](const GlobalPosition& p)
    {
        return ((p[0]-outer_left[0])*dx+(p[1]-outer_left[1])*dy)/(length*length);
    };
    const double a=fraction(inner_left),b=fraction(inner_right);
    return 0<a && a<b && b<1;
}
inline bool innerMatches(const ShoulderVertex& inner,const Vertex& road,std::size_t vertex_index)
{
    return inner.role==ShoulderRole::RoadInner && inner.road_vertex_index &&
        *inner.road_vertex_index==vertex_index && !inner.tile_id && !inner.design_offset_m &&
        inner.position==road.position && inner.chainage_m==road.uv[1];
}
inline bool outerMatches(const ShoulderVertex& outer,const Vertex& road,double max_offset)
{
    const auto& p=outer.position;
    if (outer.role!=ShoulderRole::TerrainOuter || outer.road_vertex_index || !outer.tile_id ||
        !outer.design_offset_m || outer.chainage_m!=road.uv[1] ||
        !std::isfinite(p[0]) || !std::isfinite(p[1]) || !std::isfinite(p[2]) ||
        p[0]<0 || p[1]<0 || p[0]>=WORLD_XY_LIMIT || p[1]>=WORLD_XY_LIMIT || p[2]<0 || p[2]>1200)
        return false;
    const double offset=road.position[2]-p[2];
    return std::abs(offset)<=max_offset && *outer.design_offset_m==offset &&
        *outer.tile_id==tileId(static_cast<int>(p[0]/TILE_METRES),static_cast<int>(p[1]/TILE_METRES));
}
}

// OAR shoulders do not carry UV. Explicit derived U=0/1 follows left→right
// per side, V uses the exact linked road chainage, not a renormalized interval.
// Whole supplied pair and original ribbon validated prior to projection.
// Matching a declared source SHA against caller-provided expected text is
// metadata consistency only; exact geometry links are checked independently.
namespace Detail
{
inline bool shoulderMetadataMatches(const Strip& road,const Shoulders& shoulders,
    std::string_view expected_strip_sha256)
{
    return !(!valid(road) || shoulders.schema_version!=1 || shoulders.road_id!=road.road_id ||
        shoulders.classification!="draft-road-shoulder-source-geometry" ||
        shoulders.coordinate_system!=road.coordinate_system ||
        !Detail::validDigest(expected_strip_sha256) || shoulders.source_strip_sha256!=expected_strip_sha256 ||
        shoulders.nominal_shoulder_width_m!=3 || shoulders.authoring_max_offset_m!=20 ||
        shoulders.station_count!=road.vertices.size()/2 ||
        shoulders.left.vertices.size()!=road.vertices.size() ||
        shoulders.right.vertices.size()!=road.vertices.size() ||
        shoulders.left.triangles.size()!=road.triangles.size() ||
        shoulders.right.triangles.size()!=road.triangles.size());
}
struct ShoulderSurfaces
{
    std::vector<Vertex> left,right;
};
inline std::optional<ShoulderSurfaces> shoulderSurfaces(const Strip& road,const Shoulders& shoulders)
{
    // At most two bounded surface arrays (2*65534 vertices).
    std::vector<Vertex> left,right;
    left.reserve(road.vertices.size());right.reserve(road.vertices.size());
    double max_offset=0;
    for (std::size_t i=0;i<shoulders.station_count;++i)
    {
        const auto n=2*i;
        const auto& a=road.vertices[n];const auto& b=road.vertices[n+1];
        const auto& lo=shoulders.left.vertices[n];const auto& li=shoulders.left.vertices[n+1];
        const auto& ri=shoulders.right.vertices[n];const auto& ro=shoulders.right.vertices[n+1];
        if (!Detail::innerMatches(li,a,n) || !Detail::innerMatches(ri,b,n+1) ||
            !Detail::outerMatches(lo,a,shoulders.authoring_max_offset_m) ||
            !Detail::outerMatches(ro,b,shoulders.authoring_max_offset_m) ||
            !Detail::crossSection(lo.position,li.position,ri.position,ro.position)) return std::nullopt;
        max_offset=std::max({max_offset,std::abs(*lo.design_offset_m),std::abs(*ro.design_offset_m)});
        left.push_back({lo.position,{0,lo.chainage_m}});left.push_back({li.position,{1,li.chainage_m}});
        right.push_back({ri.position,{0,ri.chainage_m}});right.push_back({ro.position,{1,ro.chainage_m}});
    }
    if (shoulders.max_abs_design_offset_m!=max_offset ||
        !Detail::validSurface(left,shoulders.left.triangles) ||
        !Detail::validSurface(right,shoulders.right.triangles) ||
        !Detail::convexShoulder(left) || !Detail::convexShoulder(right)) return std::nullopt;
    return ShoulderSurfaces{std::move(left),std::move(right)};
}
inline std::optional<ShoulderPackets> projectShouldersImpl(const Strip& road,const Shoulders& shoulders,
    std::string_view expected_strip_sha256,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count,bool include_basis)
{
    if (!shoulderMetadataMatches(road,shoulders,expected_strip_sha256)) return std::nullopt;
    const auto total=shoulders.station_count-1;
    if (first_section>=total || section_count==0 || section_count>total-first_section) return std::nullopt;
    auto surfaces=shoulderSurfaces(road,shoulders);
    if (!surfaces) return std::nullopt;
    auto l=Detail::projectSurface(road.road_id,SurfaceKind::LeftShoulder,surfaces->left,frame,first_section,section_count,include_basis);
    if (!l) return std::nullopt;
    auto r=Detail::projectSurface(road.road_id,SurfaceKind::RightShoulder,surfaces->right,frame,first_section,section_count,include_basis);
    if (!r) return std::nullopt;
    return ShoulderPackets{std::move(*l),std::move(*r)};
}
}

// Validate both linked source sides without render-frame selection.
inline bool validShoulders(const Strip& road,const Shoulders& shoulders,std::string_view expected_strip_sha256)
{
    return Detail::shoulderMetadataMatches(road,shoulders,expected_strip_sha256) &&
        Detail::shoulderSurfaces(road,shoulders).has_value();
}

inline std::optional<ShoulderPackets> projectShoulders(const Strip& road,const Shoulders& shoulders,
    std::string_view expected_strip_sha256,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count)
{
    return Detail::projectShouldersImpl(road,shoulders,expected_strip_sha256,frame,first_section,section_count,false);
}

inline std::optional<ShoulderPackets> projectAttributedShoulders(const Strip& road,const Shoulders& shoulders,
    std::string_view expected_strip_sha256,const Snapshot& frame,
    std::size_t first_section,std::size_t section_count)
{
    return Detail::projectShouldersImpl(road,shoulders,expected_strip_sha256,frame,first_section,section_count,true);
}
}
