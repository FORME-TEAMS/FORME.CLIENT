/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldpackagejson.h"
#include "formeworldroadjson.h"
#include "formeworldcityjson.h"
#include "formeworldlicensedfacadejson.h"
#include "formeworldt0403archive.h"
#include "formeworldcoastalarchive.h"
#include "formeworldcoastalmaterials.h"
#include "formeworldpackageintegrity.h"
#include <boost/json.hpp>
#include <boost/json/basic_parser_impl.hpp>
#include <initializer_list>

namespace ForMeWorldPackageJson
{
namespace
{
namespace json = boost::json;
using EC = boost::system::error_code;
using namespace ForMeWorldPackageIndex;
using Keys = std::initializer_list<std::string_view>;
struct Invalid {};

// Validate syntax and uniqueness before the DOM parser can collapse duplicate
// keys. Callbacks receive decoded UTF-8 fragments from Boost.JSON.
struct DuplicateGuard
{
    static constexpr std::size_t max_array_size = MAX_FILES;
    static constexpr std::size_t max_object_size = 32;
    static constexpr std::size_t max_string_size = MAX_PATH_BYTES;
    static constexpr std::size_t max_key_size = 64;
    static constexpr std::size_t MAX_DEPTH = 16;
    static constexpr std::size_t MAX_NUMBER_BYTES = 128;
    static constexpr std::size_t MAX_EVENTS = 1000000;
    std::vector<std::set<std::string>> objects;
    std::string key;
    std::size_t number_bytes = 0;
    std::size_t events = 0;

    static bool reject(EC& ec) { ec = json::error::syntax; return false; }
    bool event(EC& ec) { return events < MAX_EVENTS ? (++events,true) : reject(ec); }
    bool on_document_begin(EC&) { return true; }
    bool on_document_end(EC& ec) { return objects.empty() && key.empty() ? true : reject(ec); }
    bool on_array_begin(EC& ec) { return event(ec); }
    bool on_array_end(std::size_t n, EC& ec) { return n <= max_array_size ? true : reject(ec); }
    bool on_object_begin(EC& ec)
    {
        if (objects.size() >= MAX_DEPTH || !event(ec)) return reject(ec);
        objects.emplace_back();
        return true;
    }
    bool on_object_end(std::size_t n, EC& ec)
    {
        if (objects.empty() || objects.back().size() != n || n > max_object_size) return reject(ec);
        objects.pop_back();
        return true;
    }
    bool on_string_part(json::string_view, std::size_t n, EC& ec)
    { return n <= max_string_size ? true : reject(ec); }
    bool on_string(json::string_view, std::size_t n, EC& ec)
    { return n <= max_string_size ? event(ec) : reject(ec); }
    bool on_key_part(json::string_view part, std::size_t n, EC& ec)
    {
        if (n > max_key_size || part.size() > max_key_size - key.size()) return reject(ec);
        if (!part.empty()) key.append(part.data(), part.size());
        return true;
    }
    bool on_key(json::string_view part, std::size_t n, EC& ec)
    {
        if (!on_key_part(part,n,ec) || objects.empty() || objects.back().size() >= max_object_size)
            return reject(ec);
        if (!objects.back().insert(key).second) return reject(ec);
        key.clear();
        return event(ec);
    }
    bool on_number_part(json::string_view part, EC& ec)
    {
        if (part.size() > MAX_NUMBER_BYTES - number_bytes) return reject(ec);
        number_bytes += part.size();
        return true;
    }
    bool endNumber(json::string_view part, EC& ec)
    {
        if (!on_number_part(part,ec)) return false;
        number_bytes = 0;
        return event(ec);
    }
    bool on_int64(std::int64_t, json::string_view part, EC& ec) { return endNumber(part,ec); }
    bool on_uint64(std::uint64_t, json::string_view part, EC& ec) { return endNumber(part,ec); }
    bool on_double(double value, json::string_view part, EC& ec)
    { return std::isfinite(value) ? endNumber(part,ec) : reject(ec); }
    bool on_bool(bool, EC& ec) { return event(ec); }
    bool on_null(EC& ec) { return event(ec); }
    bool on_comment_part(json::string_view, EC& ec) { return reject(ec); }
    bool on_comment(json::string_view, EC& ec) { return reject(ec); }
};

bool whitespace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
json::value parseStrict(std::string_view text)
{
    if (text.empty() || text.size() > MAX_DOCUMENT_BYTES) throw Invalid{};
    json::parse_options options;
    options.max_depth = DuplicateGuard::MAX_DEPTH;
    options.numbers = json::number_precision::precise;
    json::basic_parser<DuplicateGuard> parser(options);
    EC ec;
    const auto consumed = parser.write_some(false,text.data(),text.size(),ec);
    if (ec || !parser.done() || consumed > text.size()) throw Invalid{};
    for (char c : text.substr(consumed)) if (!whitespace(c)) throw Invalid{};
    auto result = json::parse(json::string_view(text.data(),text.size()),ec,{},options);
    if (ec) throw Invalid{};
    return result;
}

const json::object& object(const json::value& value, Keys required, Keys optional = {})
{
    if (!value.is_object()) throw Invalid{};
    const auto& result = value.as_object();
    for (auto key : required)
        if (!result.contains(json::string_view(key.data(),key.size()))) throw Invalid{};
    for (const auto& member : result)
    {
        const auto key = std::string_view(member.key().data(),member.key().size());
        bool found = false;
        for (auto candidate : required) if (key == candidate) found = true;
        for (auto candidate : optional) if (key == candidate) found = true;
        if (!found) throw Invalid{};
    }
    return result;
}
const json::array& array(const json::value& value, std::size_t limit)
{
    if (!value.is_array() || value.as_array().size() > limit) throw Invalid{};
    return value.as_array();
}
std::string string(const json::value& value, bool allow_empty = false)
{
    if (!value.is_string()) throw Invalid{};
    const auto& result = value.as_string();
    if ((!allow_empty && result.empty()) || result.size() > DuplicateGuard::max_string_size) throw Invalid{};
    return {result.data(),result.size()};
}
std::optional<std::string> nullableString(const json::value& value)
{
    if (value.is_null()) return std::nullopt;
    return string(value,true);
}
bool boolean(const json::value& value)
{
    if (!value.is_bool()) throw Invalid{};
    return value.as_bool();
}
std::uint64_t integer(const json::value& value, std::uint64_t limit)
{
    std::uint64_t result;
    if (value.is_uint64()) result = value.as_uint64();
    else if (value.is_int64() && value.as_int64() >= 0) result = static_cast<std::uint64_t>(value.as_int64());
    else throw Invalid{};
    if (result > limit) throw Invalid{};
    return result;
}
double number(const json::value& value)
{
    constexpr std::int64_t exact = std::int64_t{1} << 53;
    double result;
    if (value.is_double()) result = value.as_double();
    else if (value.is_int64() && value.as_int64() >= -exact && value.as_int64() <= exact)
        result = static_cast<double>(value.as_int64());
    else if (value.is_uint64() && value.as_uint64() <= static_cast<std::uint64_t>(exact))
        result = static_cast<double>(value.as_uint64());
    else throw Invalid{};
    if (!std::isfinite(result)) throw Invalid{};
    return result;
}
Pair pair(const json::value& value)
{
    const auto& v = object(value,{"x","y"});
    return {number(v.at("x")),number(v.at("y"))};
}
GlobalPosition vector3(const json::value& value, bool origin = false)
{
    const auto& v = origin ? object(value,{"x_m","y_m","z_m"}) : object(value,{"x","y","z"});
    return {number(v.at(origin ? "x_m" : "x")),number(v.at(origin ? "y_m" : "y")),number(v.at(origin ? "z_m" : "z"))};
}
Rect rectangle(const json::value& value)
{
    const auto& v = object(value,{"min_x","min_y","max_x","max_y"});
    return {number(v.at("min_x")),number(v.at("min_y")),number(v.at("max_x")),number(v.at("max_y"))};
}
bool hashText(const std::string& value)
{
    if (value.size()!=64) return false;
    for (char c:value) if (!asciiDigit(c) && !(c>='a' && c<='f')) return false;
    return true;
}
// Check the remaining v1 metadata shapes, not hash contents or the filesystem.
void ancillary(const json::object& root)
{
    if (const auto* name = root.if_contains("display_name")) (void)string(*name);
    for (const auto& value : array(root.at("dependencies"),MAX_FILES))
    {
        const auto& d = object(value,{"asset_id","version","required"});
        (void)string(d.at("asset_id")); (void)string(d.at("version")); (void)boolean(d.at("required"));
    }
    const auto& integrity = object(root.at("integrity"),{"algorithm","manifest_hash","content_hashes"});
    if (string(integrity.at("algorithm")) != "sha256") throw Invalid{};
    const auto manifest_hash = nullableString(integrity.at("manifest_hash"));
    if (manifest_hash && !manifest_hash->empty() && !hashText(*manifest_hash)) throw Invalid{};
    std::set<std::string> names;
    for (const auto& value : array(integrity.at("content_hashes"),MAX_FILES))
    {
        const auto& item = object(value,{"path","sha256"});
        const auto path = string(item.at("path"));
        if (!relativeName(path) || !names.insert(path).second || !hashText(string(item.at("sha256")))) throw Invalid{};
    }
    const auto& build = object(root.at("build"),{"status","deterministic","created_utc","toolchain"});
    const auto status = string(build.at("status"));
    if (status!="draft" && status!="building" && status!="validated" && status!="released") throw Invalid{};
    (void)boolean(build.at("deterministic")); (void)nullableString(build.at("created_utc")); (void)string(build.at("toolchain"));
}
Manifest manifestFrom(const json::value& value)
{
    const auto& root = object(value,{"schema_version","package_id","world_id","version","coordinate_system",
        "bounds","tiles","dependencies","integrity","build","package_scope","package_files"},{"display_name"});
    Manifest m;
    m.schema_version=static_cast<int>(integer(root.at("schema_version"),1));
    m.package_id=string(root.at("package_id")); m.world_id=string(root.at("world_id"));
    m.version=string(root.at("version")); m.scope=string(root.at("package_scope"));
    const auto& c=object(root.at("coordinate_system"),{"unit","handedness","axes","origin","vertical_datum","rebase"});
    m.unit=string(c.at("unit")); m.handedness=string(c.at("handedness"));
    const auto& axes=object(c.at("axes"),{"x","y","z"});
    m.axes={string(axes.at("x")),string(axes.at("y")),string(axes.at("z"))};
    m.origin=vector3(c.at("origin"),true); m.datum=string(c.at("vertical_datum"));
    const auto& rebase=object(c.at("rebase"),{"enabled","threshold_m","policy"});
    m.rebase_enabled=boolean(rebase.at("enabled")); m.threshold=number(rebase.at("threshold_m"));
    m.rebase_policy=string(rebase.at("policy"));
    const auto& bounds=object(root.at("bounds"),{"min_m","max_m","extent_m"});
    m.minimum=vector3(bounds.at("min_m")); m.maximum=vector3(bounds.at("max_m")); m.extent=vector3(bounds.at("extent_m"));
    for (const auto& file:array(root.at("package_files"),MAX_FILES)) m.package_files.push_back(string(file));
    for (const auto& tile:array(root.at("tiles"),MAX_TILES))
    {
        const auto& t=object(tile,{"tile_id","grid_x","grid_y","origin_m","extent_m","status","source_manifest"});
        m.tiles.push_back({string(t.at("tile_id")),static_cast<int>(integer(t.at("grid_x"),99)),
            static_cast<int>(integer(t.at("grid_y"),99)),pair(t.at("origin_m")),pair(t.at("extent_m")),
            string(t.at("status")),nullableString(t.at("source_manifest"))});
    }
    ancillary(root);
    return m;
}
Spatial spatialFrom(const json::value& value)
{
    const auto& root=object(value,{"schema_version","world_id","coordinate_system","tile_size_m","tiles"});
    Spatial s;
    s.schema_version=static_cast<int>(integer(root.at("schema_version"),1));
    s.world_id=string(root.at("world_id")); s.coordinate_system=string(root.at("coordinate_system"));
    s.tile_size=integer(root.at("tile_size_m"),MAX_TILE_SIZE);
    for (const auto& tile:array(root.at("tiles"),MAX_TILES))
    {
        const auto& t=object(tile,{"tile_id","grid_x","grid_y","bounds_m","status","manifest"});
        s.tiles.push_back({string(t.at("tile_id")),static_cast<int>(integer(t.at("grid_x"),99)),
            static_cast<int>(integer(t.at("grid_y"),99)),rectangle(t.at("bounds_m")),
            string(t.at("status")),nullableString(t.at("manifest"))});
    }
    return s;
}
}

std::optional<ForMeWorldPackageIndex::Index> decode(std::string_view manifest, std::string_view spatial)
{
    try
    {
        const auto m=manifestFrom(parseStrict(manifest));
        const auto s=spatialFrom(parseStrict(spatial));
        return Index::build(m,s);
    }
    catch (const Invalid&) { return std::nullopt; }
}
}

namespace ForMeWorldRoadJson
{
namespace
{
// Reuse the same TU's existing strict duplicate guard and typed DOM readers.
// The source-bootstrap decoder above is unchanged.
namespace strict=ForMeWorldPackageJson;
namespace json=boost::json;
using ForMeWorldRoadProjection::GlobalPosition;
using ForMeWorldRoadProjection::Vertex;
using ForMeWorldRoadProjection::Triangle;
constexpr std::size_t MAX_STATIONS=2048,MAX_SOURCE_VERTICES=4096;
constexpr double WORLD_METRES=8192,MAX_HEIGHT=1200;
constexpr double WIDTH=26,MITER_LIMIT=2,GRADE_LIMIT=8,OFFSET_LIMIT=20;
void require(bool condition)
{
    if (!condition) throw strict::Invalid{};
}
template<std::size_t N>
std::array<double,N> numericArray(const json::value& value)
{
    const auto& a=strict::array(value,N);
    require(a.size()==N);
    std::array<double,N> result{};
    for (std::size_t i=0;i<N;++i) result[i]=strict::number(a[i]);
    return result;
}
bool withinDraft(const GlobalPosition& p)
{
    return 0<=p[0] && p[0]<=WORLD_METRES && 0<=p[1] && p[1]<=WORLD_METRES &&
        0<=p[2] && p[2]<=MAX_HEIGHT;
}
bool close(double a,double b)
{
    return std::abs(a-b)<=std::max(1e-9,std::abs(b)*1e-12);
}
bool closeArea(double a,double b)
{
    return std::abs(a-b)<=std::max(1e-6,std::abs(b)*1e-10);
}
bool bytesMatch(std::string_view text,std::string_view digest,std::string_view name="coast-strip.json")
{
    // Fixed logical name only for the existing supplied-byte hash contract,
    // not an actual path, manifest lookup or file operation.
    using namespace ForMeWorldPackageIntegrity;
    const std::array<DeclaredFile,1> declared{{{name,digest}}};
    const std::array<SuppliedFile,1> supplied{{{name,std::as_bytes(std::span<const char>(text.data(),text.size()))}}};
    return contentsMatch(declared,supplied);
}
void validateStations(const json::array& stations,const std::vector<GlobalPosition>& source_vertices,
    const std::vector<Vertex>& vertices,double horizontal_length)
{
    std::size_t next_source=0;
    GlobalPosition prior{};
    double previous_chainage=0,previous_terrain=0;
    for (std::size_t i=0;i<stations.size();++i)
    {
        const auto& s=strict::object(stations[i],{"x_m","y_m","source_z_m","terrain_z_m","chainage_m",
            "terrain_grade_percent","source_vertex_index","design_z_m","design_grade_percent","design_offset_m",
            "earthwork","terrain_grade_exceeds_design_limit","needs_authored_resolution"});
        const GlobalPosition centre{strict::number(s.at("x_m")),strict::number(s.at("y_m")),
            strict::number(s.at("design_z_m"))};
        const double source_z=strict::number(s.at("source_z_m"));
        const double terrain_z=strict::number(s.at("terrain_z_m")),chainage=strict::number(s.at("chainage_m"));
        const double offset=strict::number(s.at("design_offset_m"));
        require(withinDraft(centre) && 0<=source_z && source_z<=MAX_HEIGHT &&
            0<=terrain_z && terrain_z<=MAX_HEIGHT && 0<=chainage && chainage<=20000 &&
            offset==centre[2]-terrain_z && std::abs(offset)<=OFFSET_LIMIT &&
            !strict::boolean(s.at("needs_authored_resolution")) &&
            strict::string(s.at("earthwork"))==(offset>0 ? "fill" : offset<0 ? "cut" : "none"));
        const auto& left=vertices[2*i];const auto& right=vertices[2*i+1];
        const auto width=std::hypot(right.position[0]-left.position[0],right.position[1]-left.position[1]);
        require(left.uv[1]==chainage && right.uv[1]==chainage && left.position[2]==centre[2] &&
            right.position[2]==centre[2] && close((left.position[0]+right.position[0])/2,centre[0]) &&
            close((left.position[1]+right.position[1])/2,centre[1]) &&
            width>=WIDTH-1e-9 && width<=WIDTH*MITER_LIMIT+1e-9);
        if (!s.at("source_vertex_index").is_null())
        {
            const auto source_index=strict::integer(s.at("source_vertex_index"),source_vertices.size()-1);
            require(source_index==next_source && source_vertices[source_index]==GlobalPosition{centre[0],centre[1],source_z});
            ++next_source;
        }
        else require(i!=0 && i+1!=stations.size());
        const auto& terrain_grade=s.at("terrain_grade_percent");const auto& design_grade=s.at("design_grade_percent");
        const bool exceeds=strict::boolean(s.at("terrain_grade_exceeds_design_limit"));
        if (i==0)
            require(chainage==0 && terrain_grade.is_null() && design_grade.is_null() && !exceeds);
        else
        {
            const double run=std::hypot(centre[0]-prior[0],centre[1]-prior[1]);
            require(run>0 && chainage>previous_chainage && chainage-previous_chainage<=128 &&
                close(chainage-previous_chainage,run));
            const double tg=strict::number(terrain_grade),dg=strict::number(design_grade);
            require(close(tg,100*(terrain_z-previous_terrain)/run) && close(dg,100*(centre[2]-prior[2])/run) &&
                std::abs(dg)<=GRADE_LIMIT+1e-9 && exceeds==(std::abs(tg)>GRADE_LIMIT));
        }
        prior=centre;previous_chainage=chainage;previous_terrain=terrain_z;
    }
    require(next_source==source_vertices.size() && close(horizontal_length,previous_chainage));
}
}
Ribbon::Ribbon(Ribbon&& other) noexcept :
    mVertices(std::move(other.mVertices)),mTriangles(std::move(other.mTriangles)),mVerifiedSha(std::nullopt)
{
    other.mVertices.clear();other.mTriangles.clear();mVerifiedSha.swap(other.mVerifiedSha);
}

std::optional<Ribbon> decode(std::string_view text,std::optional<std::string_view> expected_sha256)
{
    if (text.empty() || text.size()>MAX_RIBBON_BYTES ||
        (expected_sha256 && !bytesMatch(text,*expected_sha256))) return std::nullopt;
    try
    {
        const auto document=strict::parseStrict(text);
        const auto& root=strict::object(document,{"schema_version","classification","coordinate_system","road_id",
            "corridor_width_m","miter_limit","uv_convention","source_vertices","stations","source_profile_sha256",
            "source_axis_sha256","source_sha256","terrain_generator_sha256","authoring_max_grade_percent",
            "authoring_max_offset_m","vertices","triangles","projected_area_m2","horizontal_length_m","section_count"});
        require(strict::integer(root.at("schema_version"),1)==1 &&
            strict::string(root.at("classification"))==CLASSIFICATION &&
            strict::string(root.at("coordinate_system"))==COORDINATES &&
            strict::string(root.at("road_id"))==ROAD_ID &&
            strict::string(root.at("uv_convention"))==UV_CONVENTION &&
            strict::number(root.at("corridor_width_m"))==WIDTH &&
            strict::number(root.at("miter_limit"))==MITER_LIMIT &&
            strict::number(root.at("authoring_max_grade_percent"))==GRADE_LIMIT &&
            strict::number(root.at("authoring_max_offset_m"))==OFFSET_LIMIT);
        for (const auto* key:{"source_profile_sha256","source_axis_sha256","source_sha256","terrain_generator_sha256"})
            require(strict::hashText(strict::string(root.at(key)))); // declared text only

        const auto& sources=strict::array(root.at("source_vertices"),MAX_SOURCE_VERTICES);
        const auto& stations=strict::array(root.at("stations"),MAX_STATIONS);
        const auto& vertices=strict::array(root.at("vertices"),2*MAX_STATIONS);
        const auto& triangles=strict::array(root.at("triangles"),2*MAX_STATIONS-2);
        require(sources.size()>=2 && stations.size()>=2 && sources.size()<=stations.size() &&
            vertices.size()==2*stations.size() && triangles.size()==vertices.size()-2 &&
            strict::integer(root.at("section_count"),MAX_STATIONS-1)==stations.size()-1);
        std::vector<GlobalPosition> source_vertices;
        source_vertices.reserve(sources.size());
        for (const auto& v:sources)
        {
            const auto p=numericArray<3>(v);require(withinDraft(p));source_vertices.push_back(p);
        }
        Ribbon result;
        result.mVertices.reserve(vertices.size());result.mTriangles.reserve(triangles.size());
        for (const auto& value:vertices)
        {
            const auto& v=strict::object(value,{"position_m","uv"});
            const auto p=numericArray<3>(v.at("position_m"));
            require(withinDraft(p));
            result.mVertices.push_back({p,numericArray<2>(v.at("uv"))});
        }
        for (const auto& value:triangles)
        {
            const auto& face=strict::array(value,3);require(face.size()==3);
            Triangle tri{};
            for (std::size_t k=0;k<3;++k)
                tri[k]=static_cast<std::uint32_t>(strict::integer(face[k],vertices.size()-1));
            result.mTriangles.push_back(tri);
        }
        // Existing typed projection admission is the authoritative geometry
        // profile, with additional producer-specific metadata consistency.
        require(ForMeWorldRoadProjection::valid(result.view()));
        const double horizontal=strict::number(root.at("horizontal_length_m"));
        const double area=strict::number(root.at("projected_area_m2"));
        require(horizontal>0 && horizontal<=20000 && area>0);
        validateStations(stations,source_vertices,result.mVertices,horizontal);
        using ForMeWorldRoadProjection::Detail::crossXY;
        long double sum=0;
        for (std::size_t i=0;i<stations.size()-1;++i)
        {
            const auto n=2*i;
            const std::array<GlobalPosition,4> corners{result.mVertices[n].position,result.mVertices[n+1].position,
                result.mVertices[n+3].position,result.mVertices[n+2].position};
            for (std::size_t k=0;k<4;++k)
                require(crossXY(corners[k],corners[(k+1)%4],corners[(k+2)%4])>1e-7);
        }
        for (const auto& face:result.mTriangles)
        {
            const auto a=crossXY(result.mVertices[face[0]].position,result.mVertices[face[1]].position,
                result.mVertices[face[2]].position)/2;
            require(a>1e-7);sum+=a;
        }
        require(closeArea(area,static_cast<double>(sum)) && closeArea(area,WIDTH*horizontal));
        if (expected_sha256) result.mVerifiedSha=std::string(*expected_sha256);
        return std::optional<Ribbon>{std::move(result)};
    }
    catch (const strict::Invalid&) { return std::nullopt; }
}

namespace
{
using ForMeWorldRoadProjection::ShoulderVertex;
using ForMeWorldRoadProjection::ShoulderRole;
using ForMeWorldRoadProjection::Strip;
using ForMeWorldRoadProjection::Detail::crossXY;
constexpr double SHOULDER_WIDTH=3;
constexpr std::size_t MAX_COAST_TILES=64;
void parseShoulderSide(const json::value& value,bool left,const Strip& road,
    const std::set<std::string>& tiles,std::set<std::string_view>& consumed,
    std::vector<ShoulderVertex>& vertices,std::vector<Triangle>& triangles)
{
    const auto& side=strict::object(value,{"vertices","triangles","projected_area_m2"});
    const auto& positions=strict::array(side.at("vertices"),2*MAX_STATIONS);
    const auto& faces=strict::array(side.at("triangles"),2*MAX_STATIONS-2);
    require(positions.size()==road.vertices.size() && faces.size()==road.triangles.size());
    vertices.reserve(positions.size());triangles.reserve(faces.size());
    for (std::size_t i=0;i<positions.size();++i)
    {
        const bool inner=left ? i%2==1 : i%2==0;
        const auto& v=inner ?
            strict::object(positions[i],{"position_m","role","chainage_m","road_vertex_index"}) :
            strict::object(positions[i],{"position_m","role","chainage_m","tile_id","design_offset_m"});
        const auto p=numericArray<3>(v.at("position_m"));
        require(withinDraft(p));
        const double chainage=strict::number(v.at("chainage_m"));
        if (inner)
        {
            require(strict::string(v.at("role"))=="road-inner");
            const auto idx=strict::integer(v.at("road_vertex_index"),road.vertices.size()-1);
            vertices.push_back({p,chainage,ShoulderRole::RoadInner,static_cast<std::uint32_t>(idx),{},{}});
        }
        else
        {
            require(strict::string(v.at("role"))=="terrain-outer" && p[0]<WORLD_METRES && p[1]<WORLD_METRES);
            const auto tile=tiles.find(strict::string(v.at("tile_id")));
            require(tile!=tiles.end());
            consumed.emplace(*tile);
            const double offset=strict::number(v.at("design_offset_m"));
            // Widened producer uses the very same miter cross-section: each
            // nominal 3m shoulder extends its road edge by 3/26 of that chord.
            const auto n=2*(i/2);
            const auto& a=road.vertices[n].position;
            const auto& b=road.vertices[n+1].position;
            const auto& edge=left ? a : b;
            const double sign=left ? -1 : 1;
            for (std::size_t axis=0;axis<2;++axis)
                require(close(p[axis],edge[axis]+sign*(b[axis]-a[axis])*SHOULDER_WIDTH/WIDTH));
            vertices.push_back({p,chainage,ShoulderRole::TerrainOuter,{},std::string_view(*tile),offset});
        }
    }
    long double sum=0;
    for (const auto& value:faces)
    {
        const auto& face=strict::array(value,3);require(face.size()==3);
        Triangle tri{};
        for (std::size_t k=0;k<3;++k)
            tri[k]=static_cast<std::uint32_t>(strict::integer(face[k],positions.size()-1));
        const double area=crossXY(vertices[tri[0]].position,vertices[tri[1]].position,vertices[tri[2]].position)/2;
        require(area>ForMeWorldRoadProjection::Detail::SHOULDER_EPS_AREA);
        sum+=area;
        triangles.push_back(tri);
    }
    const double declared_area=strict::number(side.at("projected_area_m2"));
    require(declared_area>0 && closeArea(declared_area,static_cast<double>(sum)));
}
}
std::optional<ShoulderPair> decodeShoulders(std::string_view text,const Ribbon& road,
    std::optional<std::string_view> expected_sha256)
{
    const auto& road_pin=road.verifiedSourceSha256();
    if (!road_pin || text.empty() || text.size()>MAX_SHOULDER_BYTES ||
        (expected_sha256 && !bytesMatch(text,*expected_sha256,"coast-shoulders.json"))) return std::nullopt;
    try
    {
        const auto document=strict::parseStrict(text);
        const auto& root=strict::object(document,{"schema_version","classification","coordinate_system","road_id",
            "nominal_shoulder_width_m","station_count","sides","max_abs_design_offset_m","authoring_max_offset_m",
            "source_inventory_sha256","source_strip_sha256","verified_consumed_tiles"});
        require(strict::integer(root.at("schema_version"),1)==1 &&
            strict::string(root.at("classification"))==SHOULDER_CLASSIFICATION &&
            strict::string(root.at("coordinate_system"))==COORDINATES &&
            strict::string(root.at("road_id"))==ROAD_ID &&
            strict::number(root.at("nominal_shoulder_width_m"))==SHOULDER_WIDTH &&
            strict::number(root.at("authoring_max_offset_m"))==OFFSET_LIMIT &&
            strict::hashText(strict::string(root.at("source_inventory_sha256"))) &&
            strict::string(root.at("source_strip_sha256"))==*road_pin);
        const auto strip=road.view();
        require(ForMeWorldRoadProjection::valid(strip));
        ShoulderPair result;
        auto& storage=*result.mStorage;
        storage.stations=strict::integer(root.at("station_count"),MAX_STATIONS);
        require(storage.stations==strip.vertices.size()/2);
        storage.strip_sha=*road_pin;
        storage.max_offset=strict::number(root.at("max_abs_design_offset_m"));
        require(0<=storage.max_offset && storage.max_offset<=OFFSET_LIMIT);
        std::string previous;
        for (const auto& value:strict::array(root.at("verified_consumed_tiles"),MAX_COAST_TILES))
        {
            const auto& tile=strict::object(value,{"id","sha256"});
            auto id=strict::string(tile.at("id"));
            require(id.size()==5 && id[0]=='T' && id[1]=='0' && id[2]>='0' && id[2]<='7' &&
                id[3]=='0' && id[4]>='0' && id[4]<='7' && previous<id &&
                strict::hashText(strict::string(tile.at("sha256"))));
            previous=id;
            storage.tiles.insert(std::move(id));
        }
        const auto& sides=strict::object(root.at("sides"),{"left","right"});
        std::set<std::string_view> consumed;
        parseShoulderSide(sides.at("left"),true,strip,storage.tiles,consumed,storage.left,storage.left_triangles);
        parseShoulderSide(sides.at("right"),false,strip,storage.tiles,consumed,storage.right,storage.right_triangles);
        // Every outer tile must be declared and every declaration consumed.
        // This verifies metadata closure only, not the actual RAW32 contents.
        require(consumed.size()==storage.tiles.size() &&
            ForMeWorldRoadProjection::validShoulders(strip,result.view(),*road_pin));
        if (expected_sha256) storage.verified_sha=std::string(*expected_sha256);
        return std::optional<ShoulderPair>{std::move(result)};
    }
    catch (const strict::Invalid&) { return std::nullopt; }
}

namespace
{
using ForMeWorldRoadProjection::Pair;
// Do not raise the shared SAX max_array_size/event/depth limits: this
// particular producer artifact fits them. Larger inputs are unsupported.
constexpr std::size_t MAX_MARK_VERTICES_PER_BAND=strict::DuplicateGuard::max_array_size;
constexpr std::size_t MAX_MARK_FACES_PER_BAND=MAX_MARK_VERTICES_PER_BAND/3;
constexpr std::size_t MAX_MARK_VERTICES=3*MAX_MARK_VERTICES_PER_BAND;
constexpr std::size_t MAX_MARK_FACES=3*MAX_MARK_FACES_PER_BAND;
constexpr double UV_EPS_AREA=1e-12,UV_TOL=1e-10;
double crossUV(const Pair& a,const Pair& b,const Pair& c)
{
    return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);
}
struct PaintVertex
{
    GlobalPosition p;
    Pair uv;
    std::size_t source;
};
PaintVertex parsePaintVertex(const json::value& value,const Strip& road,const ForMeWorldRoadPaint::Band& band)
{
    const auto& vertex=strict::object(value,{"position_m","uv","source_face_index"});
    PaintVertex result{numericArray<3>(vertex.at("position_m")),numericArray<2>(vertex.at("uv")),
        static_cast<std::size_t>(strict::integer(vertex.at("source_face_index"),road.triangles.size()-1))};
    const auto& uv=result.uv;
    require(withinDraft(result.p) && uv[0]>=band.u_bounds[0]-UV_TOL &&
        uv[0]<=band.u_bounds[1]+UV_TOL && uv[1]>=0 && uv[1]<=road.vertices.back().uv[1]+UV_TOL);
    const auto& face=road.triangles[result.source];
    const auto& a=road.vertices[face[0]];
    const auto& b=road.vertices[face[1]];
    const auto& c=road.vertices[face[2]];
    const auto det=crossUV(a.uv,b.uv,c.uv);
    require(det>UV_EPS_AREA);
    const double w1=crossUV(a.uv,uv,c.uv)/det,w2=crossUV(a.uv,b.uv,uv)/det,w0=1-w1-w2;
    require(std::min({w0,w1,w2})>=-UV_TOL && std::max({w0,w1,w2})<=1+UV_TOL);
    for (std::size_t k=0;k<3;++k)
        require(close(result.p[k],a.position[k]+w1*(b.position[k]-a.position[k])+w2*(c.position[k]-a.position[k])));
    return result;
}
struct PaintCounts { std::size_t vertices,faces; };
PaintCounts parsePaintBand(const json::value& value,const Strip& road,const ForMeWorldRoadPaint::Band& band)
{
    const auto& s=strict::object(value,{"id","material_id","u_bounds","dash_on_m","dash_period_m",
        "uv_area","projected_area_m2","vertices","triangles"});
    require(strict::string(s.at("id"))==band.id && strict::string(s.at("material_id"))==band.material_id &&
        numericArray<2>(s.at("u_bounds"))==band.u_bounds);
    if (band.dash_on_m)
        require(strict::number(s.at("dash_on_m"))==*band.dash_on_m &&
            strict::number(s.at("dash_period_m"))==*band.dash_period_m);
    else require(s.at("dash_on_m").is_null() && s.at("dash_period_m").is_null());
    const auto& vertices=strict::array(s.at("vertices"),MAX_MARK_VERTICES_PER_BAND);
    const auto& faces=strict::array(s.at("triangles"),MAX_MARK_FACES_PER_BAND);
    require(vertices.size()==3*faces.size());
    const double length=road.vertices.back().uv[1];
    long double sum_uv=0,sum_xy=0;
    std::size_t previous_source=0;
    for (std::size_t i=0;i<faces.size();++i)
    {
        const auto& f=strict::array(faces[i],3);
        require(f.size()==3);
        const auto n=3*i;
        // The producer emits unshared triangle-local vertices; reject unused
        // or multiply referenced vertices and noncanonical index ordering.
        for (std::size_t k=0;k<3;++k)
            require(strict::integer(f[k],vertices.size()-1)==n+k);
        const auto a=parsePaintVertex(vertices[n],road,band);
        const auto b=parsePaintVertex(vertices[n+1],road,band);
        const auto c=parsePaintVertex(vertices[n+2],road,band);
        require(a.source==b.source && a.source==c.source && a.source>=previous_source);
        previous_source=a.source;
        if (band.dash_on_m)
        {
            const double first=std::min({a.uv[1],b.uv[1],c.uv[1]});
            const double last=std::max({a.uv[1],b.uv[1],c.uv[1]});
            const double begin=std::floor(first / *band.dash_period_m) * *band.dash_period_m;
            require(last<=begin+*band.dash_on_m+UV_TOL);
        }
        const double uv_area=crossUV(a.uv,b.uv,c.uv)/2;
        const double xy_area=crossXY(a.p,b.p,c.p)/2;
        require(uv_area>UV_EPS_AREA && xy_area>0);
        sum_uv+=uv_area;sum_xy+=xy_area;
    }
    const double declared_uv=strict::number(s.at("uv_area")),declared_xy=strict::number(s.at("projected_area_m2"));
    const auto cycles=band.dash_on_m ? std::floor(length / *band.dash_period_m) : 0;
    const auto on_length=band.dash_on_m ? cycles * *band.dash_on_m +
        std::min(*band.dash_on_m,length-cycles * *band.dash_period_m) : length;
    const double expected_uv=on_length*(band.u_bounds[1]-band.u_bounds[0]);
    const auto nearUV=[](double a,double b){return std::abs(a-b)<=std::max(1e-9,std::abs(b)*1e-10);};
    require(declared_uv>=0 && declared_xy>=0 && nearUV(declared_uv,static_cast<double>(sum_uv)) &&
        nearUV(static_cast<double>(sum_uv),expected_uv) && closeArea(declared_xy,static_cast<double>(sum_xy)));
    // Area/parent/band checks are not a full nonoverlap or clipping proof.
    return {vertices.size(),faces.size()};
}
}
PaintProfile::PaintProfile(PaintProfile&& other) noexcept :
    mVerifiedSha(std::move(other.mVerifiedSha)),mRoadSha(std::move(other.mRoadSha)),mSourceFaceCount(other.mSourceFaceCount)
{
    other.mVerifiedSha.clear();other.mRoadSha.clear();other.mSourceFaceCount=0;
}
std::optional<PaintProfile> decodePaint(std::string_view text,const Ribbon& road,std::string_view expected_sha256)
{
    const auto& road_pin=road.verifiedSourceSha256();
    if (!road_pin || text.empty() || text.size()>MAX_MARKING_BYTES ||
        !bytesMatch(text,expected_sha256,"coast-markings.json")) return std::nullopt;
    try
    {
        const auto document=strict::parseStrict(text);
        const auto& root=strict::object(document,{"schema_version","classification","coordinate_system","road_id",
            "source_strip_sha256","source_face_count","surface_count","vertex_count","triangle_count","surfaces"});
        require(strict::integer(root.at("schema_version"),1)==1 &&
            strict::string(root.at("classification"))==PAINT_CLASSIFICATION &&
            strict::string(root.at("coordinate_system"))==COORDINATES &&
            strict::string(root.at("road_id"))==ROAD_ID &&
            strict::string(root.at("source_strip_sha256"))==*road_pin &&
            strict::integer(root.at("surface_count"),3)==3);
        const auto strip=road.view();
        PaintProfile result;
        result.mRoadSha=*road_pin;
        result.mSourceFaceCount=static_cast<std::size_t>(strict::integer(root.at("source_face_count"),2*MAX_STATIONS-2));
        // Existing typed paint admission is reused; the returned band storage
        // consists only of known canonical literals and numeric values.
        const auto profile=result.view();
        require(ForMeWorldRoadPaint::valid(strip,profile,*road_pin));
        const auto& surfaces=strict::array(root.at("surfaces"),3);
        require(surfaces.size()==3);
        PaintCounts totals{};
        for (std::size_t i=0;i<surfaces.size();++i)
        {
            const auto counts=parsePaintBand(surfaces[i],strip,profile.bands[i]);
            totals.vertices+=counts.vertices;totals.faces+=counts.faces;
        }
        require(strict::integer(root.at("vertex_count"),MAX_MARK_VERTICES)==totals.vertices &&
            strict::integer(root.at("triangle_count"),MAX_MARK_FACES)==totals.faces);
        result.mVerifiedSha=std::string(expected_sha256);
        return std::optional<PaintProfile>{std::move(result)};
    }
    catch (const strict::Invalid&) { return std::nullopt; }
}
}

namespace ForMeWorldCityJson
{
namespace
{
namespace strict=ForMeWorldPackageJson;
namespace json=boost::json;
void require(bool condition)
{
    if (!condition) throw strict::Invalid{};
}
bool bytesMatch(std::string_view text,std::string_view digest,std::size_t limit,std::string_view name)
{
    if (text.empty() || text.size()>limit || !Mass::Detail::digest(digest)) return false;
    using namespace ForMeWorldPackageIntegrity;
    const std::array<DeclaredFile,1> declared{{{name,digest}}};
    const std::array<SuppliedFile,1> supplied{{{name,std::as_bytes(std::span<const char>(text.data(),text.size()))}}};
    return contentsMatch(declared,supplied);
}
template<std::size_t N>
std::array<double,N> numbers(const json::value& value)
{
    const auto& a=strict::array(value,N);require(a.size()==N);
    std::array<double,N> result{};
    for (std::size_t i=0;i<N;++i) result[i]=strict::number(a[i]);
    return result;
}
void geometry(const json::object& row,std::array<Mass::GlobalPosition,8>& vertices,
    std::array<Mass::Triangle,12>& triangles)
{
    const auto& v=strict::array(row.at("vertices"),8);require(v.size()==8);
    for (std::size_t i=0;i<v.size();++i) vertices[i]=numbers<3>(v[i]);
    const auto& t=strict::array(row.at("triangles"),12);require(t.size()==12);
    for (std::size_t i=0;i<t.size();++i)
    {
        const auto& triangle=strict::array(t[i],3);require(triangle.size()==3);
        for (std::size_t k=0;k<3;++k) triangles[i][k]=static_cast<std::uint32_t>(strict::integer(triangle[k],7));
    }
}
constexpr std::array<std::string_view,6> SOURCE_PATHS{"source-assets/buildings/central-city-T0403-blockout.json",
    "world/region-index/planning-tiles.csv","world/roads-and-transport/road-network-draft.geojson",
    "world/hydrology/river-network-draft.geojson","world/hydrology/inland-waterbodies-draft.geojson",
    "source-assets/terrain/generate_world_tile.py"};
}
std::optional<MassDocument> decodeMass(std::string_view text,std::string_view expected_sha256)
{
    if (!bytesMatch(text,expected_sha256,MAX_MASS_BYTES,"city-mass.json")) return std::nullopt;
    try
    {
        const auto document=strict::parseStrict(text);
        const auto& root=strict::object(document,{"schema_version","classification","world_id","tile_id","coordinate_system",
            "provenance","building_count","vertex_count","triangle_count","source_sha256","source_inventory_sha256",
            "terrain_sha256","terrain_samples_per_axis","authoring_exclusion_margin_m","buildings"});
        MassDocument result;auto& storage=*result.mStorage;auto& meta=storage.metadata;
        const auto owned=[&](const json::value& value){return storage.own(strict::string(value));};
        meta.schema_version=static_cast<int>(strict::integer(root.at("schema_version"),1));
        meta.classification=owned(root.at("classification"));meta.world_id=owned(root.at("world_id"));
        meta.tile_id=owned(root.at("tile_id"));meta.coordinate_system=owned(root.at("coordinate_system"));meta.provenance=owned(root.at("provenance"));
        meta.building_count=static_cast<std::size_t>(strict::integer(root.at("building_count"),Mass::MAX_BUILDINGS));
        meta.vertex_count=static_cast<std::size_t>(strict::integer(root.at("vertex_count"),8*Mass::MAX_BUILDINGS));
        meta.triangle_count=static_cast<std::size_t>(strict::integer(root.at("triangle_count"),12*Mass::MAX_BUILDINGS));
        const auto& pins=strict::object(root.at("source_sha256"),{"source-assets/buildings/central-city-T0403-blockout.json",
            "world/region-index/planning-tiles.csv","world/roads-and-transport/road-network-draft.geojson",
            "world/hydrology/river-network-draft.geojson","world/hydrology/inland-waterbodies-draft.geojson",
            "source-assets/terrain/generate_world_tile.py"});
        for (std::size_t i=0;i<SOURCE_PATHS.size();++i)
            meta.source_sha256[i]=owned(pins.at(json::string_view(SOURCE_PATHS[i].data(),SOURCE_PATHS[i].size())));
        meta.source_inventory_sha256=owned(root.at("source_inventory_sha256"));meta.terrain_sha256=owned(root.at("terrain_sha256"));
        meta.terrain_samples_per_axis=static_cast<std::size_t>(strict::integer(root.at("terrain_samples_per_axis"),1024));
        meta.authoring_exclusion_margin_m=strict::number(root.at("authoring_exclusion_margin_m"));
        const auto& rows=strict::array(root.at("buildings"),Mass::MAX_BUILDINGS);
        require(rows.size()==meta.building_count && !rows.empty());
        storage.buildings.reserve(rows.size());
        for (const auto& value:rows)
        {
            const auto& row=strict::object(value,{"key","asset_id","instance_id","use","bounds_xy_m","authored_mass_height_m",
                "terrain_min_m","terrain_max_m","terrain_grid_intersections","draft_exclusion_distance_m","base_z_m","roof_z_m","vertices","triangles"});
            Mass::Building b{};
            b.key=owned(row.at("key"));b.asset_id=owned(row.at("asset_id"));b.instance_id=owned(row.at("instance_id"));b.use=owned(row.at("use"));
            b.bounds_xy_m=numbers<4>(row.at("bounds_xy_m"));b.authored_mass_height_m=strict::number(row.at("authored_mass_height_m"));
            b.terrain_min_m=strict::number(row.at("terrain_min_m"));b.terrain_max_m=strict::number(row.at("terrain_max_m"));
            b.terrain_grid_intersections=static_cast<std::size_t>(strict::integer(row.at("terrain_grid_intersections"),11000));
            b.draft_exclusion_distance_m=strict::number(row.at("draft_exclusion_distance_m"));
            b.base_z_m=strict::number(row.at("base_z_m"));b.roof_z_m=strict::number(row.at("roof_z_m"));
            geometry(row,b.vertices,b.triangles);storage.buildings.push_back(b);
        }
        require(Mass::valid(result.view()));storage.verified_sha=expected_sha256;
        return std::optional<MassDocument>{std::move(result)};
    }
    catch (const strict::Invalid&) { return std::nullopt; }
}
std::optional<DetailsDocument> decodeDetails(std::string_view text,const MassDocument& mass,
    std::string_view expected_sha256,const Snapshot& frame)
{
    const auto parent=mass.verifiedSourceSha256();
    if (!parent || !bytesMatch(text,expected_sha256,MAX_DETAILS_BYTES,"city-details.json")) return std::nullopt;
    try
    {
        const auto document=strict::parseStrict(text);
        const auto& root=strict::object(document,{"schema_version","classification","world_id","tile_id","coordinate_system",
            "provenance","building_count","component_count","facade_panel_count","roof_crown_count","vertex_count","triangle_count",
            "source_parent_sha256","source_style_sha256","terrain_sha256","source_inventory_sha256","buildings"});
        DetailsDocument result;auto& storage=*result.mStorage;auto& meta=storage.metadata;
        const auto owned=[&](const json::value& value){return storage.own(strict::string(value));};
        meta.schema_version=static_cast<int>(strict::integer(root.at("schema_version"),1));
        meta.classification=owned(root.at("classification"));meta.world_id=owned(root.at("world_id"));
        meta.tile_id=owned(root.at("tile_id"));meta.coordinate_system=owned(root.at("coordinate_system"));meta.provenance=owned(root.at("provenance"));
        meta.building_count=static_cast<std::size_t>(strict::integer(root.at("building_count"),Mass::MAX_BUILDINGS));
        meta.component_count=static_cast<std::size_t>(strict::integer(root.at("component_count"),Details::MAX_COMPONENTS));
        meta.facade_panel_count=static_cast<std::size_t>(strict::integer(root.at("facade_panel_count"),Details::MAX_COMPONENTS));
        meta.roof_crown_count=static_cast<std::size_t>(strict::integer(root.at("roof_crown_count"),Mass::MAX_BUILDINGS));
        meta.vertex_count=static_cast<std::size_t>(strict::integer(root.at("vertex_count"),8*Details::MAX_COMPONENTS));
        meta.triangle_count=static_cast<std::size_t>(strict::integer(root.at("triangle_count"),12*Details::MAX_COMPONENTS));
        meta.source_parent_sha256=owned(root.at("source_parent_sha256"));require(meta.source_parent_sha256==*parent);
        meta.source_style_sha256=owned(root.at("source_style_sha256"));meta.terrain_sha256=owned(root.at("terrain_sha256"));
        meta.source_inventory_sha256=owned(root.at("source_inventory_sha256"));
        const auto& groups=strict::array(root.at("buildings"),Mass::MAX_BUILDINGS);
        require(groups.size()==meta.building_count && groups.size()==mass.view().buildings.size() && !groups.empty());
        storage.groups.reserve(groups.size());storage.components.resize(groups.size());
        std::size_t total=0;
        for (std::size_t i=0;i<groups.size();++i)
        {
            const auto& row=strict::object(groups[i],{"parent_asset_id","parent_instance_id","key","use","parent_bounds_m",
                "expanded_bounds_xy_m","component_count","components"});
            Details::Group group{};
            group.parent_asset_id=owned(row.at("parent_asset_id"));group.parent_instance_id=owned(row.at("parent_instance_id"));
            group.key=owned(row.at("key"));group.use=owned(row.at("use"));
            group.parent_bounds=numbers<6>(row.at("parent_bounds_m"));group.expanded_bounds=numbers<4>(row.at("expanded_bounds_xy_m"));
            group.component_count=static_cast<std::size_t>(strict::integer(row.at("component_count"),Details::MAX_PER_BUILDING));
            const auto& components=strict::array(row.at("components"),Details::MAX_PER_BUILDING);
            require(!components.empty() && components.size()==group.component_count && total<=meta.component_count &&
                components.size()<=meta.component_count-total);
            total+=components.size();auto& destination=storage.components[i];destination.reserve(components.size());
            for (const auto& value:components)
            {
                const auto& item=strict::object(value,{"component_key","component_id","kind","anchor_face","material_id","bounds_m","vertices","triangles"});
                Details::Component c{};
                c.key=owned(item.at("component_key"));c.id=owned(item.at("component_id"));c.kind=owned(item.at("kind"));
                c.anchor_face=owned(item.at("anchor_face"));c.material_id=owned(item.at("material_id"));c.bounds=numbers<6>(item.at("bounds_m"));
                geometry(item,c.vertices,c.triangles);destination.push_back(c);
            }
            group.components=destination;storage.groups.push_back(group);
        }
        require(total==meta.component_count && Details::project(mass.view(),result.view(),*parent,frame).has_value());
        storage.verified_sha=expected_sha256;
        return std::optional<DetailsDocument>{std::move(result)};
    }
    catch (const strict::Invalid&) { return std::nullopt; }
}

std::optional<MaterialsDocument> decodeMaterials(std::string_view text,const MassDocument& mass,const DetailsDocument& details,
    std::string_view expected_sha256,const Snapshot& frame)
{
    const auto mass_pin=mass.verifiedSourceSha256(),details_pin=details.verifiedSourceSha256();
    if (!mass_pin || !details_pin || !bytesMatch(text,expected_sha256,MAX_MATERIAL_BYTES,"city-materials.json")) return std::nullopt;
    try
    {
        const auto document=strict::parseStrict(text);
        const auto& root=strict::object(document,{"schema_version","classification","world_id","tile_id","coordinate_system",
            "provenance","uv_units","material_count","solid_count","face_count","triangle_count","face_corner_count",
            "source_mass_sha256","source_details_sha256","source_palette_sha256","terrain_sha256","source_inventory_sha256","materials","solids"});
        MaterialsDocument result;auto& storage=*result.mStorage;auto& meta=storage.metadata;
        const auto owned=[&](const json::value& value){return storage.own(strict::string(value));};
        meta.schema_version=static_cast<int>(strict::integer(root.at("schema_version"),1));
        meta.classification=owned(root.at("classification"));meta.world_id=owned(root.at("world_id"));
        meta.tile_id=owned(root.at("tile_id"));meta.coordinate_system=owned(root.at("coordinate_system"));
        meta.provenance=owned(root.at("provenance"));meta.uv_units=owned(root.at("uv_units"));
        meta.material_count=static_cast<std::size_t>(strict::integer(root.at("material_count"),Materials::MATERIAL_COUNT));
        meta.solid_count=static_cast<std::size_t>(strict::integer(root.at("solid_count"),Materials::MAX_SOLIDS));
        meta.face_count=static_cast<std::size_t>(strict::integer(root.at("face_count"),6*Materials::MAX_SOLIDS));
        meta.triangle_count=static_cast<std::size_t>(strict::integer(root.at("triangle_count"),12*Materials::MAX_SOLIDS));
        meta.face_corner_count=static_cast<std::size_t>(strict::integer(root.at("face_corner_count"),24*Materials::MAX_SOLIDS));
        meta.source_mass_sha256=owned(root.at("source_mass_sha256"));meta.source_details_sha256=owned(root.at("source_details_sha256"));
        require(meta.source_mass_sha256==*mass_pin && meta.source_details_sha256==*details_pin && details.view().source_parent_sha256==*mass_pin);
        meta.source_palette_sha256=owned(root.at("source_palette_sha256"));meta.terrain_sha256=owned(root.at("terrain_sha256"));
        meta.source_inventory_sha256=owned(root.at("source_inventory_sha256"));
        require(meta.material_count==Materials::MATERIAL_COUNT && meta.solid_count>0 &&
            meta.solid_count==mass.view().building_count+details.view().component_count &&
            meta.face_count==6*meta.solid_count && meta.triangle_count==12*meta.solid_count && meta.face_corner_count==24*meta.solid_count);
        const auto& palette=strict::object(root.at("materials"),{Materials::IDS[0],Materials::IDS[1],Materials::IDS[2],Materials::IDS[3],
            Materials::IDS[4],Materials::IDS[5],Materials::IDS[6],Materials::IDS[7],Materials::IDS[8],Materials::IDS[9],
            Materials::IDS[10],Materials::IDS[11],Materials::IDS[12]});
        storage.palette.reserve(Materials::MATERIAL_COUNT);
        for (auto id:Materials::IDS)
        {
            const auto& row=strict::object(palette.at(json::string_view(id.data(),id.size())),{"base_color_linear_rgb","roughness","metallic"});
            storage.palette.push_back({storage.own(std::string(id)),numbers<3>(row.at("base_color_linear_rgb")),
                strict::number(row.at("roughness")),strict::number(row.at("metallic"))});
        }
        const auto& solids=strict::array(root.at("solids"),Materials::MAX_SOLIDS);require(solids.size()==meta.solid_count);
        storage.solids.reserve(solids.size());
        for (const auto& value:solids)
        {
            const auto& row=strict::object(value,{"source_solid_id","parent_instance_id","kind","faces"});
            Materials::Solid solid{};
            solid.source_solid_id=owned(row.at("source_solid_id"));solid.parent_instance_id=owned(row.at("parent_instance_id"));
            solid.kind=owned(row.at("kind"));
            const auto& faces=strict::array(row.at("faces"),6);require(faces.size()==6);
            for (std::size_t i=0;i<faces.size();++i)
            {
                const auto& item=strict::object(faces[i],{"face","material_id","triangle_indices","vertex_indices","uv_m"});
                auto& face=solid.faces[i];face.face=owned(item.at("face"));face.material_id=owned(item.at("material_id"));
                const auto& triangles=strict::array(item.at("triangle_indices"),2);require(triangles.size()==2);
                for (std::size_t j=0;j<2;++j) face.triangle_indices[j]=static_cast<std::uint32_t>(strict::integer(triangles[j],11));
                const auto& vertices=strict::array(item.at("vertex_indices"),4);require(vertices.size()==4);
                for (std::size_t j=0;j<4;++j) face.vertex_indices[j]=static_cast<std::uint32_t>(strict::integer(vertices[j],7));
                const auto& uvs=strict::array(item.at("uv_m"),4);require(uvs.size()==4);
                for (std::size_t j=0;j<4;++j) face.uv_m[j]=numbers<2>(uvs[j]);
            }
            storage.solids.push_back(solid);
        }
        require(Materials::project(mass.view(),details.view(),result.view(),*mass_pin,*details_pin,frame).has_value());
        storage.verified_sha=expected_sha256;
        return std::optional<MaterialsDocument>{std::move(result)};
    }
    catch (const strict::Invalid&) { return std::nullopt; }
}
}

namespace ForMeWorldLicensedFacadeJson
{
namespace
{
namespace strict=ForMeWorldPackageJson;
namespace json=boost::json;
void require(bool condition) {if (!condition) throw strict::Invalid{};}
template<std::size_t N> std::array<double,N> numbers(const json::value& value)
{
    const auto& a=strict::array(value,N);require(a.size()==N);
    std::array<double,N> result{};for (std::size_t i=0;i<N;++i) result[i]=strict::number(a[i]);return result;
}
}
std::optional<BindingDocument> decode(const Source::Bundle& source,const City::MassDocument& mass,
    const City::DetailsDocument& details,const Fac::Snapshot& frame)
{
    const auto mass_pin=mass.verifiedSourceSha256(),details_pin=details.verifiedSourceSha256();
    const auto file=source.bindingBytes();
    if (!mass_pin || *mass_pin!=Fac::MASS_SHA || !details_pin || *details_pin!=Fac::DETAILS_SHA ||
        details.view().source_parent_sha256!=*mass_pin || !file || file->name!=Source::BINDING_PATH ||
        file->bytes.size()!=Source::FILES[3].size) return std::nullopt;
    try
    {
        const std::array<Source::Integrity::DeclaredFile,1> expected{{{Source::BINDING_PATH,Source::BINDING_SHA}}};
        const std::array<Source::Integrity::SuppliedFile,1> supplied{{*file}};
        require(Source::Integrity::contentsMatch(expected,supplied));
        const auto document=strict::parseStrict({reinterpret_cast<const char*>(file->bytes.data()),file->bytes.size()});
        const auto& root=strict::object(document,{"schema_version","classification","world_id","tile_id","coordinate_system",
            "source_asset_manifest_path","source_scope","source_asset_manifest_sha256","source_mass_sha256","source_details_sha256",
            "source_promenades_sha256","source_street_sha256","source_inventory_sha256","terrain_sha256",
            "source_to_local_enu_transform_row_major","scale","wall_plane_standoff_m","bay_width_m","bay_height_m",
            "section_count","bay_count","expanded_vertex_count","expanded_triangle_count","projected_fallback_component_count","sections","bays"});
        BindingDocument result;auto& storage=*result.mStorage;auto& meta=storage.metadata;
        const auto owned=[&](const json::value& v){return storage.own(strict::string(v));};
        const auto ids=[&](const json::value& v,std::size_t limit,std::vector<std::string_view>& out)
        {
            for (const auto& entry:strict::array(v,limit)) out.push_back(owned(entry));
        };
        meta.schema_version=static_cast<int>(strict::integer(root.at("schema_version"),1));
        meta.classification=owned(root.at("classification"));meta.world_id=owned(root.at("world_id"));
        meta.tile_id=owned(root.at("tile_id"));meta.coordinate_system=owned(root.at("coordinate_system"));
        meta.source_asset_manifest_path=owned(root.at("source_asset_manifest_path"));meta.source_scope=owned(root.at("source_scope"));
        meta.source_asset_manifest_sha256=owned(root.at("source_asset_manifest_sha256"));meta.source_mass_sha256=owned(root.at("source_mass_sha256"));
        meta.source_details_sha256=owned(root.at("source_details_sha256"));meta.source_promenades_sha256=owned(root.at("source_promenades_sha256"));
        meta.source_street_sha256=owned(root.at("source_street_sha256"));meta.source_inventory_sha256=owned(root.at("source_inventory_sha256"));
        meta.terrain_sha256=owned(root.at("terrain_sha256"));
        const auto& transform=strict::array(root.at("source_to_local_enu_transform_row_major"),3);require(transform.size()==3);
        for (std::size_t i=0;i<3;++i)
        {
            const auto& row=strict::array(transform[i],3);require(row.size()==3);
            for (std::size_t j=0;j<3;++j)
            {
                const auto& v=row[j];require(v.is_int64() || v.is_uint64());
                require(strict::number(v)==Fac::Lamp::ENU[i][j]);meta.source_to_local_enu_transform_row_major[i][j]=Fac::Lamp::ENU[i][j];
            }
        }
        meta.scale=strict::number(root.at("scale"));meta.wall_plane_standoff_m=strict::number(root.at("wall_plane_standoff_m"));
        meta.bay_width_m=strict::number(root.at("bay_width_m"));meta.bay_height_m=strict::number(root.at("bay_height_m"));
        meta.section_count=strict::integer(root.at("section_count"),Fac::SECTIONS);meta.bay_count=strict::integer(root.at("bay_count"),Fac::BAYS);
        meta.expanded_vertex_count=strict::integer(root.at("expanded_vertex_count"),99012);
        meta.expanded_triangle_count=strict::integer(root.at("expanded_triangle_count"),125001);
        meta.projected_fallback_component_count=strict::integer(root.at("projected_fallback_component_count"),Fac::FALLBACKS);
        const auto& sections=strict::array(root.at("sections"),Fac::SECTIONS);const auto& bays=strict::array(root.at("bays"),Fac::BAYS);
        require(sections.size()==Fac::SECTIONS && bays.size()==Fac::BAYS);
        for (std::size_t i=0;i<sections.size();++i)
        {
            const auto& row=strict::object(sections[i],{"parent_key","parent_instance_id","fallback_mass_asset_id","anchor_face",
                "replacement_bay_ids","projected_fallback_visual_component_ids"});
            auto& s=storage.sections[i];s.parent_key=owned(row.at("parent_key"));s.parent_instance_id=owned(row.at("parent_instance_id"));
            s.fallback_mass_asset_id=owned(row.at("fallback_mass_asset_id"));s.anchor_face=owned(row.at("anchor_face"));
            ids(row.at("replacement_bay_ids"),9,storage.section_bays[i]);ids(row.at("projected_fallback_visual_component_ids"),Fac::FALLBACKS,storage.section_fallbacks[i]);
            s.replacement_bay_ids=storage.section_bays[i];s.projected_fallback_visual_component_ids=storage.section_fallbacks[i];
        }
        for (std::size_t i=0;i<bays.size();++i)
        {
            const auto& row=strict::object(bays[i],{"bay_id","parent_instance_id","module_asset_id","anchor_face","row","column","origin_m",
                "quarter_turns_ccw","world_bounds_m","projected_fallback_component_ids","expanded_building_clearance_m","promenade_clearance_m",
                "street_furniture_clearance_m","draft_exclusion_clearance_m"});
            auto& q=storage.bays[i];q.bay_id=owned(row.at("bay_id"));q.parent_instance_id=owned(row.at("parent_instance_id"));
            q.module_asset_id=owned(row.at("module_asset_id"));q.anchor_face=owned(row.at("anchor_face"));
            q.row=strict::integer(row.at("row"),3);q.column=strict::integer(row.at("column"),3);q.origin=numbers<3>(row.at("origin_m"));
            q.quarter_turns_ccw=static_cast<int>(strict::integer(row.at("quarter_turns_ccw"),3));q.world_bounds=numbers<6>(row.at("world_bounds_m"));
            ids(row.at("projected_fallback_component_ids"),Fac::FALLBACKS,storage.bay_fallbacks[i]);q.projected_fallback_component_ids=storage.bay_fallbacks[i];
            q.expanded_building_clearance=strict::number(row.at("expanded_building_clearance_m"));q.promenade_clearance=strict::number(row.at("promenade_clearance_m"));
            q.street_furniture_clearance=strict::number(row.at("street_furniture_clearance_m"));q.draft_exclusion_clearance=strict::number(row.at("draft_exclusion_clearance_m"));
        }
        require(Fac::project(source.geometry(),mass.view(),details.view(),result.view(),PINS,frame).has_value());
        return std::optional<BindingDocument>{std::move(result)};
    }
    catch (const strict::Invalid&) {return std::nullopt;}
    catch (const std::bad_alloc&) {return std::nullopt;}
}
}

namespace ForMeWorldT0403Archive::Detail
{
std::optional<Index> decodeIndex(std::string_view manifest,std::string_view spatial,
    std::span<const Source::Integrity::DeclaredFile> selected)
{
    namespace strict=ForMeWorldPackageJson;
    if (selected.size()!=14 || selected[0].name!=SPATIAL || selected[0].sha256!=SPATIAL_SHA ||
        selected[1].name!=MASS || selected[1].sha256!=Fac::MASS_SHA ||
        selected[2].name!=DETAILS || selected[2].sha256!=Fac::DETAILS_SHA) return std::nullopt;
    for (std::size_t i=0;i<Source::FILES.size();++i)
        if (selected[3+i].name!=Source::FILES[i].path || selected[3+i].sha256!=Source::FILES[i].sha256) return std::nullopt;
    try
    {
        const auto document=strict::parseStrict(manifest);
        const auto m=strict::manifestFrom(document);
        const auto s=strict::spatialFrom(strict::parseStrict(spatial));
        if (m.package_id!="forme.world.t0403-source" || m.version!="0.1.0" || m.scope!="source-bootstrap" || m.world_id!=Fac::Mass::WORLD ||
            m.package_files.size()!=48 || m.tiles.size()!=1 || s.tiles.size()!=1 || s.tiles[0].id!=Fac::Mass::TILE || s.tiles[0].bounds!=Fac::Mass::BOUNDS) return std::nullopt;
        const auto& integrity=document.as_object().at("integrity").as_object();
        if (strict::string(integrity.at("manifest_hash"))!="35b5876486633f2158a7036a4553ab03c1f3df90635a34f1a052dacbbdc44bd4") return std::nullopt;
        const auto& hashes=strict::array(integrity.at("content_hashes"),51);if (hashes.size()!=51) return std::nullopt;
        std::map<std::string,std::string> claims;
        for (const auto& entry:hashes)
        {
            const auto& item=strict::object(entry,{"path","sha256"});
            if (!claims.emplace(strict::string(item.at("path")),strict::string(item.at("sha256"))).second) return std::nullopt;
        }
        std::set<std::string_view> seen;
        for (const auto& member:selected)
        {
            if (!seen.insert(member.name).second) return std::nullopt;
            const auto it=claims.find(std::string(member.name));
            if (it==claims.end() || it->second!=member.sha256 ||
                (member.name!=SPATIAL && std::find(m.package_files.begin(),m.package_files.end(),member.name)==m.package_files.end())) return std::nullopt;
        }
        return Index::build(m,s);
    }
    catch (const strict::Invalid&) {return std::nullopt;}
    catch (const std::bad_alloc&) {return std::nullopt;}
}
}

namespace ForMeWorldCoastalArchive::Detail
{
std::optional<Index> decodeIndex(std::string_view manifest,std::string_view spatial,std::span<const Integrity::DeclaredFile> selected,Revision revision)
{
    namespace strict=ForMeWorldPackageJson;
    const auto tiles=tilesFor(revision);const auto pins=terrainPinsFor(revision);
    if (tiles.empty() || pins.size()!=tiles.size() || selected.size()!=4+tiles.size()) return std::nullopt;
    const bool v011=revision==Revision::V011;
    const std::array<Integrity::DeclaredFile,4> prefix{{{SPATIAL,v011?SPATIAL_V011_SHA:SPATIAL_SHA},
        {"build/source/ROAD-COAST-01/strip.json",RIBBON_SHA},{"build/source/ROAD-COAST-01/shoulders.json",SHOULDERS_SHA},
        {"build/source/ROAD-COAST-01/markings.json",PAINT_SHA}}};
    for (std::size_t i=0;i<prefix.size();++i) if (selected[i].name!=prefix[i].name || selected[i].sha256!=prefix[i].sha256) return std::nullopt;
    try
    {
        for (std::size_t i=0;i<tiles.size();++i)
            if (selected[4+i].name!=std::string("build/source/ROAD-COAST-01/terrain/")+std::string(tiles[i])+".raw" || selected[4+i].sha256!=pins[i]) return std::nullopt;
        const auto document=strict::parseStrict(manifest);
        const auto m=strict::manifestFrom(document);const auto s=strict::spatialFrom(strict::parseStrict(spatial));
        if (m.package_id!="forme.world.coastal-source" || m.version!=(v011?"0.1.1":"0.1.0") || m.scope!="source-bootstrap" || m.world_id!="FORME-WORLD-MAIN" ||
            m.package_files.size()!=(v011?57u:54u) || m.tiles.size()!=tiles.size() || s.tiles.size()!=tiles.size() || s.tile_size!=1024) return std::nullopt;
        for (std::size_t i=0;i<tiles.size();++i) if (m.tiles[i].id!=tiles[i] || s.tiles[i].id!=tiles[i]) return std::nullopt;
        const auto& integrity=document.as_object().at("integrity").as_object();
        if (strict::string(integrity.at("manifest_hash"))!=(v011?"212f755e8a42d976869684cc5e109cea7ad8ccf0c1f6ad65cce6e9cf2e50b0a2":"cfb82e06517fddb45117418f372fcdbec26fd46083e6b77897be984a95ab2214")) return std::nullopt;
        const std::size_t count=v011?60:57;
        const auto& hashes=strict::array(integrity.at("content_hashes"),count);if (hashes.size()!=count) return std::nullopt;
        std::map<std::string,std::string> claims;
        for (const auto& entry:hashes)
        {
            const auto& item=strict::object(entry,{"path","sha256"});
            if (!claims.emplace(strict::string(item.at("path")),strict::string(item.at("sha256"))).second) return std::nullopt;
        }
        for (const auto& member:selected)
        {
            const auto it=claims.find(std::string(member.name));
            if (it==claims.end() || it->second!=member.sha256 ||
                (member.name!=SPATIAL && std::find(m.package_files.begin(),m.package_files.end(),member.name)==m.package_files.end())) return std::nullopt;
        }
        return Index::build(m,s);
    }
    catch (const strict::Invalid&) {return std::nullopt;}
    catch (const std::bad_alloc&) {return std::nullopt;}
}
}

namespace ForMeWorldCoastalMaterials::Detail
{
namespace
{
namespace strict=ForMeWorldPackageJson;
namespace json=boost::json;
void require(bool b){if(!b)throw strict::Invalid{};}
std::string_view text(const std::vector<std::byte>& b){return {reinterpret_cast<const char*>(b.data()),b.size()};}
Pair pair(const json::value& v)
{
    const auto& a=strict::array(v,2);require(a.size()==2);return {strict::number(a[0]),strict::number(a[1])};
}
void readUvs(const json::value& v,std::vector<Pair>& out)
{
    const auto& a=strict::array(v,1540);require(a.size()==1540);out.reserve(a.size());for (const auto& uv:a) out.push_back(pair(uv));
}
void inventory(std::string_view text)
{
    const auto doc=strict::parseStrict(text);const auto m=strict::manifestFrom(doc);
    require(m.package_id=="forme.world.coastal-source" && m.version=="0.1.1" && m.scope=="source-bootstrap" && m.package_files.size()==57);
    const auto& integrity=doc.as_object().at("integrity").as_object();
    require(strict::string(integrity.at("manifest_hash"))=="212f755e8a42d976869684cc5e109cea7ad8ccf0c1f6ad65cce6e9cf2e50b0a2");
    const auto& hashes=strict::array(integrity.at("content_hashes"),60);require(hashes.size()==60);
    std::map<std::string,std::string> claims;
    for (const auto& v:hashes) {const auto& r=strict::object(v,{"path","sha256"});require(claims.emplace(strict::string(r.at("path")),strict::string(r.at("sha256"))).second);}
    for (const auto& f:FILES)
    {
        const auto it=claims.find(std::string(f.path));require(it!=claims.end() && it->second==f.sha && std::find(m.package_files.begin(),m.package_files.end(),f.path)!=m.package_files.end());
    }
}
void manifest(const std::array<std::vector<std::byte>,10>& bytes,std::size_t i,std::string_view asset)
{
    const auto doc=strict::parseStrict(text(bytes[i]));
    const auto& m=strict::object(doc,{"acquired_utc_date","asset_id","authors","classification","derivation","derivative_resolution","license","license_uri","maps","metallic_factor","nominal_texture_repeat_m","normal_convention","original_resolution","provenance_note","provider","provider_asset_id","provider_license","scale_note","schema_version","source_page"},{"official_files_url","provider_dimensions_mm"});
    require(strict::integer(m.at("schema_version"),1)==1 && strict::string(m.at("asset_id"))==asset && strict::string(m.at("classification"))=="licensed-source-pbr-texture-set" && strict::string(m.at("license"))=="CC0-1.0" && strict::string(m.at("provider"))=="Poly Haven" && strict::number(m.at("metallic_factor"))==0 && pair(m.at("derivative_resolution"))==Pair{1024,1024} && pair(m.at("nominal_texture_repeat_m"))==Pair{2.1,2.1});
    const auto& maps=strict::object(m.at("maps"),{"base_color","normal_gl","roughness"});
    constexpr std::array<const char*,3> keys{"base_color","normal_gl","roughness"},names{"base-color-1k.png","normal-gl-1k.png","roughness-1k.png"},space{"srgb","linear-vector-xyz-positive-y","linear-scalar"},mode{"RGB","RGB","L"};
    for (std::size_t k=0;k<3;++k)
    {
        const auto& map=strict::object(maps.at(keys[k]),{"derivative","source"});require(map.at("source").is_object());
        const auto& r=strict::object(map.at("derivative"),{"color_space","file","max_value","min_value","mode","sha256","size_bytes"},{"unit_vector_check"});
        const auto& file=FILES[i+1+k];require(strict::string(r.at("file"))==names[k] && strict::string(r.at("color_space"))==space[k] && strict::string(r.at("mode"))==mode[k] && strict::string(r.at("sha256"))==file.sha && strict::integer(r.at("size_bytes"),file.size)==file.size);
    }
}
}
std::optional<Uvs> parse(std::string_view world_manifest,const std::array<std::vector<std::byte>,10>& bytes,const Json::Ribbon& ribbon,const Json::ShoulderPair& shoulders)
{
    try
    {
        if(ribbon.verifiedSourceSha256()!=Coast::RIBBON_SHA || shoulders.verifiedSourceSha256()!=Coast::SHOULDERS_SHA) return std::nullopt;
        std::array<Coast::Integrity::DeclaredFile,FILES.size()> expected{};std::array<Coast::Integrity::SuppliedFile,FILES.size()> supplied{};
        for (std::size_t i=0;i<FILES.size();++i)
        {
            require(bytes[i].size()==FILES[i].size);expected[i]={FILES[i].path,FILES[i].sha};supplied[i]={FILES[i].path,bytes[i]};
        }
        require(Coast::Integrity::contentsMatch(expected,supplied));inventory(world_manifest);manifest(bytes,2,Asphalt::MATERIAL_ID);manifest(bytes,6,GRAVEL_ID);
        Uvs out;const auto a_doc=strict::parseStrict(text(bytes[0]));
        const auto& a=strict::object(a_doc,{"classification","coordinate_system","material_id","material_manifest_path","parent_triangle_count","parent_vertex_count","road_id","schema_version","source_material_manifest_sha256","source_road_sha256","source_vertex_uv","texture_repeat_m","transverse_width_max_m","transverse_width_min_m","uv_convention"});
        require(strict::integer(a.at("schema_version"),1)==1 && strict::string(a.at("classification"))=="licensed-road-visual-material-source-binding" && strict::string(a.at("coordinate_system"))==Json::COORDINATES && strict::string(a.at("material_id"))==Asphalt::MATERIAL_ID && strict::string(a.at("material_manifest_path"))==Asphalt::MANIFEST_PATH && strict::integer(a.at("parent_triangle_count"),1538)==1538 && strict::integer(a.at("parent_vertex_count"),1540)==1540 && strict::string(a.at("road_id"))==Json::ROAD_ID && strict::string(a.at("source_material_manifest_sha256"))==Asphalt::MANIFEST_SHA && strict::string(a.at("source_road_sha256"))==Coast::RIBBON_SHA && pair(a.at("texture_repeat_m"))==Pair{2.1,2.1} && strict::string(a.at("uv_convention"))==Asphalt::UV_CONVENTION);
        readUvs(a.at("source_vertex_uv"),out.value[0]);out.min_width=strict::number(a.at("transverse_width_min_m"));out.max_width=strict::number(a.at("transverse_width_max_m"));
        require(Asphalt::valid(ribbon.view(),out.asphaltView(),Coast::RIBBON_SHA,Asphalt::MANIFEST_SHA));
        const auto g_doc=strict::parseStrict(text(bytes[1]));
        const auto& g=strict::object(g_doc,{"classification","coordinate_system","cross_slope_metric_comparisons","material_id","material_manifest_path","nominal_shoulder_width_m","parent_triangle_count","parent_vertex_count","road_id","road_inner_identity_comparisons","schema_version","scope","sides","source_asphalt_binding_sha256","source_inventory_sha256","source_markings_sha256","source_material_manifest_sha256","source_road_sha256","source_shoulders_sha256","station_count","texture_repeat_m","uv_convention","verified_consumed_tiles"});
        require(strict::integer(g.at("schema_version"),1)==1 && strict::string(g.at("classification"))=="licensed-road-shoulder-visual-material-source-binding" && strict::string(g.at("coordinate_system"))==Json::COORDINATES && strict::string(g.at("material_id"))==GRAVEL_ID && strict::string(g.at("material_manifest_path"))==GRAVEL_MANIFEST && strict::number(g.at("nominal_shoulder_width_m"))==3 && strict::integer(g.at("parent_triangle_count"),3076)==3076 && strict::integer(g.at("parent_vertex_count"),3080)==3080 && strict::string(g.at("road_id"))==Json::ROAD_ID && strict::integer(g.at("station_count"),770)==770 && pair(g.at("texture_repeat_m"))==Pair{2.1,2.1});
        for (const auto* key:{"cross_slope_metric_comparisons","road_inner_identity_comparisons"}) require(strict::integer(g.at(key),1540)==1540);
        require(strict::string(g.at("source_asphalt_binding_sha256"))==ASPHALT_BINDING && strict::string(g.at("source_inventory_sha256"))=="9fb49d1956669e107ab6cc8051b788511e0679f044be370f3c330d128be06be0" && strict::string(g.at("source_markings_sha256"))==Coast::PAINT_SHA && strict::string(g.at("source_material_manifest_sha256"))==GRAVEL_SHA && strict::string(g.at("source_road_sha256"))==Coast::RIBBON_SHA && strict::string(g.at("source_shoulders_sha256"))==Coast::SHOULDERS_SHA);
        require(strict::string(g.at("scope"))=="Visual material candidate only; original road ribbon and marking surfaces, both shoulders, outer RAW32 bindings and geometry/layout/fallback unchanged. No road deformation, collision, drainage, LOD, displacement, runtime rendering or texture activation." && strict::string(g.at("uv_convention"))=="U signed actual 3D cross-section distance from original road inner edge divided by repeat (left negative, right positive); V existing horizontal centreline chainage divided by repeat, unwrapped. Metric across slope; lengthwise not isometric on curves/grades. Repeat sampling required. No claim of source-material seam blending or runtime tangent basis.");
        const auto& consumed=strict::array(g.at("verified_consumed_tiles"),Coast::TILES.size());require(consumed.size()==Coast::TILES.size());
        for (std::size_t i=0;i<consumed.size();++i)
        {
            const auto& t=strict::object(consumed[i],{"id","sha256"});require(strict::string(t.at("id"))==Coast::TILES[i] && strict::string(t.at("sha256"))==Coast::TERRAIN_SHA[i]);
        }
        const auto& sides=strict::object(g.at("sides"),{"left","right"});const auto source=shoulders.view();const auto road=ribbon.view();
        require(Road::validShoulders(road,source,Coast::RIBBON_SHA));
        for (std::size_t s=0;s<2;++s)
        {
            const auto* name=s==0?"left":"right";const auto& side=strict::object(sides.at(name),{"cross_slope_metric_comparisons","cross_slope_width_max_m","cross_slope_width_min_m","horizontal_width_max_m","horizontal_width_min_m","max_cross_slope_metric_error_m","parent_triangle_count","parent_vertex_count","road_inner_identity_comparisons","side","source_vertex_uv"});
            require(strict::string(side.at("side"))==name && strict::integer(side.at("parent_triangle_count"),1538)==1538 && strict::integer(side.at("parent_vertex_count"),1540)==1540);
            for (const auto* key:{"cross_slope_metric_comparisons","road_inner_identity_comparisons"}) require(strict::integer(side.at(key),770)==770);
            readUvs(side.at("source_vertex_uv"),out.value[1+s]);const auto& uv=out.value[1+s];const auto& geom=s==0?source.left:source.right;
            double min_h=std::numeric_limits<double>::infinity(),max_h=0,min_w=min_h,max_w=0;
            for (std::size_t i=0;i<1540;i+=2)
            {
                const auto& l=geom.vertices[i].position;const auto& r=geom.vertices[i+1].position;
                const double h=std::hypot(r[0]-l[0],r[1]-l[1]),w=std::hypot(h,r[2]-l[2]);
                require(h>0 && std::isfinite(w));min_h=std::min(min_h,h);max_h=std::max(max_h,h);min_w=std::min(min_w,w);max_w=std::max(max_w,w);
                const auto inner=i+(s==0?1:0),outer=i+(s==0?0:1);const double v=road.vertices[i].uv[1]/2.1;
                require(uv[inner]==Pair{0,v} && uv[outer][1]==v && Asphalt::Detail::close(uv[outer][0],(s==0?-1:1)*w/2.1));
            }
            require(Asphalt::Detail::close(strict::number(side.at("horizontal_width_min_m")),min_h) && Asphalt::Detail::close(strict::number(side.at("horizontal_width_max_m")),max_h) && Asphalt::Detail::close(strict::number(side.at("cross_slope_width_min_m")),min_w) && Asphalt::Detail::close(strict::number(side.at("cross_slope_width_max_m")),max_w));
            const double error=strict::number(side.at("max_cross_slope_metric_error_m"));require(error>=0 && error<=1e-10);
            for (const auto& t:geom.triangles) require(Road::Detail::positive(uv[t[0]],uv[t[1]],uv[t[2]]));
        }
        return out;
    }
    catch (const strict::Invalid&) {return std::nullopt;}
    catch (const std::bad_alloc&) {return std::nullopt;}
}
}
