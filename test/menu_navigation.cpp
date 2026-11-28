#include "input_device/MenuNavigation.h"
#include <cassert>
#include <cstdint>

int main()
{
    using D = MenuNavigation::Direction;
    MenuNavigation stick;
    assert(stick.update(0, 29000, 0, 10) == D::Down);
    assert(stick.update(27000, 14000, 0, 50) == D::None);
    assert(stick.update(0, 29000, 0, 900) == D::None);
    assert(stick.update(0, 0, 0, 910) == D::None);
    assert(stick.update(0, 29000, 0, 920) == D::None); // Brief bounce.
    assert(stick.update(0, 0, 0, 930) == D::None);
    assert(stick.update(0, 11000, 0, 970) == D::None);
    assert(stick.update(0, 0, 0, 980) == D::None);
    assert(stick.update(0, -29000, 0, 1020) == D::Up);

    MenuNavigation pad;
    assert(pad.update(30000, 0, MenuNavigation::Down, 10) == D::Down);
    assert(pad.update(0, 0, MenuNavigation::Down, 1000) == D::None);
    assert(pad.update(0, 0, MenuNavigation::Down | MenuNavigation::Right, 1020) == D::None);
    assert(pad.update(0, 0, 0, 1030) == D::None);
    assert(pad.update(0, 0, MenuNavigation::Right, 1070) == D::Right);

    MenuNavigation slider;
    const std::uint32_t nearWrap = UINT32_MAX - 100;
    assert(slider.update(-30000, 0, 0, nearWrap, true) == D::Left);
    assert(slider.update(-30000, 0, 0, 298, true) == D::None);
    assert(slider.update(-30000, 0, 0, 299, true) == D::Left);
    assert(slider.update(-30000, 0, 0, 374, true) == D::Left);
    assert(slider.update(-30000, 0, 0, 449) == D::None);
}
