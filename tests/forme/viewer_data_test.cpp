// Copyright (C) 2026, ForMe.World contributors.
// SPDX-License-Identifier: LGPL-2.1-only
#include "formeviewerdata.h"
#include <cassert>
#include <iostream>
int main()
{
    using namespace ForMeViewerData;
    assert(valid(1,"ForMe.World","Новости мира: добро пожаловать","1.2.3","http://185.173.93.200:8002/web/downloads/"));
    assert(valid(1,"ForMe.World","","",""));
    assert(!valid(2,"ForMe.World","","",""));
    assert(!valid(1,"other","","",""));
    assert(!valid(1,"ForMe.World",std::string(2049,'a'),"",""));
    assert(!valid(1,"ForMe.World","a\nb","",""));
    assert(!valid(1,"ForMe.World",std::string("\xC0\xAF"),"",""));
    assert(!valid(1,"ForMe.World","Новости","<script>",""));
    for (const char* url:{"https://evil.example/file", "https://outside.invalid/releases", "http://185.173.93.200:8002/web-evil", "http://185.173.93.200:8002/web/../other", "http://185.173.93.200:8002/web?redirect=evil", "http://185.173.93.200:9000/web/download", "file:///tmp/client", "fmw:///app/login"})
        assert(!allowedDownload(url));
    assert(allowedDownload("http://185.173.93.200:8002/web/downloads/client.zip"));
    assert(downloadOrEmpty("https://outside.invalid/releases").empty());
    assert(valid(1,"ForMe.World","Новости","1.2",downloadOrEmpty("https://outside.invalid/file")));
    assert(downloadOrEmpty("https://185.173.93.200:8002/web/client.zip")=="https://185.173.93.200:8002/web/client.zip");
    std::cout<<"PASS ForMe metadata version, Cyrillic, UTF-8, bounded text and own download destinations\n";
}
