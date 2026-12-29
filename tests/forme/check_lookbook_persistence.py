#!/usr/bin/env python3
"""Exercise production lookbook persistence functions with filesystem and serializer stubs."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = (root / 'indra/newview/fsforme_fittingroom.cpp').read_text(encoding='utf-8')
start = source.index('bool readFormeLookbook(')
end = source.index('\nstd::string fittingItemType', start)
functions = source[start:end]
delete = source[source.index('getChild<LLButton>("lookbook_delete")'):source.index('getChild<LLButton>("fitting_capture_preview")')]
assert delete.index('saveFormeLookbook(updated)') < delete.index('LLFile::remove(path)')
assert 'LLUUID::validate(selected_id)' in delete
assert 'path != expected_path || referenced' in delete
assert '(*it)["file"].asString() == path' in delete
fixture = r'''
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
using llstat = struct stat;
using LLFILE = FILE;
#define LL_WARNS(x) std::cerr
#define LL_ENDL std::endl
#include <iostream>
std::string root;
bool fail_rename = false;
struct LLSD { std::string value; static LLSD emptyArray(){ return {"VALID:empty"}; } bool isArray() const { return value.rfind("VALID:",0)==0; } };
struct LLSDSerialize {
 static int fromXML(LLSD& s, std::istream& i) { std::getline(i,s.value,'\0'); return s.isArray() ? 1 : 0; }
 static int toPrettyXML(const LLSD& s, std::ostream& o) { o << s.value; return 1; }
};
struct LLUUID { void generate() {} std::string asString() const { static int n=0; return std::to_string(++n); } };
struct LLFile {
 static int stat(const std::string& p, llstat* s) { return ::stat(p.c_str(),s); }
 static std::string getContents(const std::string& p) { std::ifstream f(p); return std::string(std::istreambuf_iterator<char>(f),{}); }
 static int mkdir(const std::string& p) { int r=::mkdir(p.c_str(),0700); return r && errno!=EEXIST ? r : 0; }
 static FILE* fopen(const std::string& p,const char* m) { return ::fopen(p.c_str(),m); }
 static int close(FILE* f) { return fclose(f); }
 static int rename(const std::string& a,const std::string& b) { return fail_rename ? -1 : ::rename(a.c_str(),b.c_str()); }
 static int remove(const std::string& p) { return ::remove(p.c_str()); }
};
std::string formeLookbookDirectory() { return root + "/lookbook"; }
std::string formeLookbookMetadataPath() { return formeLookbookDirectory()+"/lookbook.xml"; }
''' + functions + r'''
int main(int, char** argv) {
 root=argv[1]; LLSD s;
 assert(readFormeLookbook(s));
 assert(saveFormeLookbook(LLSD{"VALID:one"}));
 assert(readFormeLookbook(s) && s.value=="VALID:one");
 fail_rename=true;
 assert(!saveFormeLookbook(LLSD{"VALID:two"}));
 assert(LLFile::getContents(formeLookbookMetadataPath())=="VALID:one");
 fail_rename=false;
 { std::ofstream f(formeLookbookMetadataPath()); f << "corrupt"; }
 assert(!readFormeLookbook(s));
 assert(!saveFormeLookbook(LLSD{"VALID:replacement"}));
 assert(LLFile::getContents(formeLookbookMetadataPath())=="corrupt");
 { std::ofstream f(formeLookbookMetadataPath()); }
 assert(!saveFormeLookbook(LLSD{"VALID:replacement"}));
 assert(LLFile::getContents(formeLookbookMetadataPath()).empty());
}
'''
with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / 'test.cpp'
    cpp.write_text(fixture)
    exe = Path(tmp) / 'test'
    subprocess.run(['c++', '-std=c++17', '-Wall', '-Wextra', str(cpp), '-o', str(exe)], check=True)
    subprocess.run([str(exe), tmp], check=True)
print('PASS lookbook persistence: missing, valid, failed replace, corrupt and empty catalogue')
