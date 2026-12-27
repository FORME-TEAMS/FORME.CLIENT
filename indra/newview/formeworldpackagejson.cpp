/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldpackagejson.h"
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
