#pragma once

#include <Import.h>
#include <Import_NW4R.hpp>

namespace Rgnsel {

void SetPaneText(nw4r::lyt::Layout* layout, const char* pane, u16* text);

class Pointer {
public:
    Pointer();

    void Init(nw4r::lyt::ArcResourceAccessor* arc);

    void Calc(u32 player, nw4r::lyt::DrawInfo* drawInfo, float x, float y, float rot);

    void Draw(nw4r::lyt::DrawInfo* drawInfo);

    void SetEnabled(u32 player);

    void SetDisabled(u32 player);

private:
    FILL(0x0, 0x20);
};

} // namespace Rgnsel
