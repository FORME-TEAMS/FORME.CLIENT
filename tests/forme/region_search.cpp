// Author: For Me Team (LifeGold)
#include "../../indra/newview/formeregionsearch.h"
#include <cassert>

int main()
{
    ForMeRegionSearch s;
    auto begin = [&]{ s.start("Дом", 1); s.block("Дом", 2, false); };
    auto end = [&]{ s.block("Дом", 0, true); };
    begin();
    s.block("Домик", 0, true);
    assert(!s.ready("Дом", 1));
    end();
    assert(s.ready("Дом", 1) && s.target == 2);
    assert(!s.ready("Дом", 3));
    begin(); end();
    assert(!s.ready("Дома", 1));
    begin(); s.block("Дом", 3, false); end();
    assert(!s.ready("Дом", 1));
    begin(); s.expires = {}; end();
    assert(!s.ready("Дом", 1) && !s.pending);
    begin(); end(); s.expires = {};
    assert(!s.ready("Дом", 1));
    s.start("Дом", 1); s.block("Домик", 2, false); end();
    assert(!s.ready("Дом", 1));
}
