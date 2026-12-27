/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldpackagedirectory.h"
#if defined(__linux__) || defined(__APPLE__)
#include <cerrno>
#include <dirent.h>
#include <fcntl.h>
#include <memory>
#include <set>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#endif

namespace ForMeWorldPackageDirectory
{
#if defined(__linux__) || defined(__APPLE__)
namespace
{
using namespace ForMeWorldPackageIntegrity;
using ForMeWorldPackageIndex::relativeName;
using ForMeWorldPackageIndex::MAX_FILES;
constexpr std::string_view MANIFEST_NAME="world/world.manifest.json";

struct Fd
{
    int value=-1;
    explicit Fd(int fd):value(fd) {}
    ~Fd() { if (value>=0) ::close(value); }
    Fd(const Fd&)=delete;
    Fd& operator=(const Fd&)=delete;
    int release() { const int result=value; value=-1; return result; }
};
struct CloseDirectory
{
    void operator()(DIR* value) const { if (value) ::closedir(value); }
};
struct OwnedFile
{
    std::string name;
    std::vector<std::byte> bytes;
};
struct State
{
    dev_t device;
    uid_t owner;
    std::set<std::string_view> expected;
    std::set<std::string> seen;
    std::vector<OwnedFile> files;
    std::size_t entries=0, total=0;
    bool manifest=false;
};

bool protectedEntry(const struct stat& st,const State& state)
{
    return st.st_dev==state.device && st.st_uid==state.owner && !(st.st_mode&(S_IWGRP|S_IWOTH));
}
// Deliberately ignore access time: ordinary directory enumeration/read can
// update it. This detects observable changes, not hostile concurrent races.
bool sameStat(const struct stat& a,const struct stat& b)
{
    if (a.st_dev!=b.st_dev || a.st_ino!=b.st_ino || a.st_uid!=b.st_uid ||
        a.st_mode!=b.st_mode || a.st_nlink!=b.st_nlink || a.st_size!=b.st_size) return false;
#if defined(__APPLE__)
    return a.st_mtimespec.tv_sec==b.st_mtimespec.tv_sec && a.st_mtimespec.tv_nsec==b.st_mtimespec.tv_nsec &&
           a.st_ctimespec.tv_sec==b.st_ctimespec.tv_sec && a.st_ctimespec.tv_nsec==b.st_ctimespec.tv_nsec;
#else
    return a.st_mtim.tv_sec==b.st_mtim.tv_sec && a.st_mtim.tv_nsec==b.st_mtim.tv_nsec &&
           a.st_ctim.tv_sec==b.st_ctim.tv_sec && a.st_ctim.tv_nsec==b.st_ctim.tv_nsec;
#endif
}
ssize_t readRetry(int fd,void* data,std::size_t size)
{
    ssize_t count;
    do { count=::read(fd,data,size); } while (count<0 && errno==EINTR);
    return count;
}
bool readFile(int directory,const char* name,const std::string& logical,const struct stat& before,State& state)
{
    if (!S_ISREG(before.st_mode) || before.st_nlink!=1 || !protectedEntry(before,state) ||
        before.st_size<0 || static_cast<std::uintmax_t>(before.st_size)>MAX_FILE_BYTES) return false;
    const bool manifest=logical==MANIFEST_NAME;
    if (manifest ? state.manifest : !state.expected.contains(logical) || state.seen.contains(logical)) return false;
    const std::size_t size=static_cast<std::size_t>(before.st_size);
    if (!manifest && size>MAX_TOTAL_BYTES-state.total) return false;
    Fd file(::openat(directory,name,O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC));
    struct stat opened{},after{};
    if (file.value<0 || ::fstat(file.value,&opened)!=0 || !sameStat(before,opened)) return false;
    if (manifest)
    {
        state.manifest=true; // required regular entry, intentionally no content read
        return ::fstat(file.value,&after)==0 && sameStat(opened,after);
    }
    OwnedFile result{logical,std::vector<std::byte>(size)};
    std::size_t offset=0;
    while (offset<size)
    {
        const auto count=readRetry(file.value,result.bytes.data()+offset,size-offset);
        if (count<=0) return false;
        offset+=static_cast<std::size_t>(count);
    }
    std::byte extra{};
    if (readRetry(file.value,&extra,1)!=0 || ::fstat(file.value,&after)!=0 || !sameStat(opened,after)) return false;
    state.total+=size;
    state.seen.insert(logical);
    state.files.push_back(std::move(result));
    return true;
}
bool walk(int directory,const std::string& prefix,std::size_t depth,State& state)
{
    struct stat initial{},end{};
    if (::fstat(directory,&initial)!=0 || !S_ISDIR(initial.st_mode) || !protectedEntry(initial,state)) return false;
    // Open an independent directory cursor; dup() would share the caller's offset.
    Fd cursor(::openat(directory,".",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC));
    struct stat cursor_stat{};
    if (cursor.value<0 || ::fstat(cursor.value,&cursor_stat)!=0 || !sameStat(initial,cursor_stat)) return false;
    std::unique_ptr<DIR,CloseDirectory> listing(::fdopendir(cursor.value));
    if (!listing) return false;
    cursor.release(); // fdopendir owns it now
    while (true)
    {
        errno=0;
        dirent* item=::readdir(listing.get());
        if (!item)
        {
            if (errno!=0) return false;
            break;
        }
        const std::string_view name=item->d_name;
        if (name=="." || name=="..") continue;
        if (++state.entries>MAX_ENTRIES || !relativeName(name)) return false;
        std::string logical=prefix;
        if (!logical.empty()) logical+='/';
        logical+=name;
        if (!relativeName(logical)) return false;
        struct stat child{};
        if (::fstatat(directory,item->d_name,&child,AT_SYMLINK_NOFOLLOW)!=0 || !protectedEntry(child,state)) return false;
        if (S_ISDIR(child.st_mode))
        {
            if (depth>=MAX_DEPTH) return false;
            Fd next(::openat(directory,item->d_name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC));
            struct stat opened{};
            if (next.value<0 || ::fstat(next.value,&opened)!=0 || !sameStat(child,opened) ||
                !walk(next.value,logical,depth+1,state)) return false;
        }
        else if (!readFile(directory,item->d_name,logical,child,state)) return false;
    }
    return ::fstat(directory,&end)==0 && sameStat(initial,end);
}
bool shaText(std::string_view value)
{
    if (value.size()!=64) return false;
    for (char c:value)
        if (!ForMeWorldPackageIndex::asciiDigit(c) && !(c>='a' && c<='f')) return false;
    return true;
}
}
#endif

bool contentsMatchDirectory(int root_fd,std::span<const ForMeWorldPackageIntegrity::DeclaredFile> expected)
{
#if defined(__linux__) || defined(__APPLE__)
    if (expected.empty() || expected.size()>MAX_FILES) return false;
    struct stat root{};
    if (::fstat(root_fd,&root)!=0 || !S_ISDIR(root.st_mode) || root.st_uid!=::geteuid()) return false;
    State state{root.st_dev,root.st_uid,{},{},{},0,0,false};
    if (!protectedEntry(root,state)) return false;
    for (const auto& file:expected)
        if (!relativeName(file.name) || file.name==MANIFEST_NAME || !shaText(file.sha256) ||
            !state.expected.insert(file.name).second) return false;
    state.files.reserve(expected.size());
    if (!walk(root_fd,"",0,state) || !state.manifest || state.seen.size()!=expected.size()) return false;
    std::vector<SuppliedFile> supplied;
    supplied.reserve(state.files.size());
    for (const auto& file:state.files) supplied.push_back({file.name,file.bytes});
    return contentsMatch(expected,supplied);
#else
    (void)root_fd; (void)expected;
    return false;
#endif
}
}
