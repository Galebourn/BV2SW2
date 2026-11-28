#include "input_device/MenuNavigation.h"
#include <cassert>
#include <cstdint>

int main()
{
    using D = MenuNavigation::Direction;
    MenuNavigation nav;
    // Slight diagonal tilt must keep the intended vertical direction.
    assert(nav.update(15000, 28000, 0, 0) == D::Down);
    assert(nav.update(19000, 27000, 0, 50) == D::None);
    assert(nav.update(22000, 21000, 0, 499) == D::None);
    assert(nav.update(22000, 21000, 0, 500) == D::Down);
    assert(nav.update(15000, 28000, 0, 679) == D::None);
    assert(nav.update(15000, 28000, 0, 680) == D::Down);
    assert(nav.update(0, 0, 0, 690) == D::None);
    assert(nav.update(-15000, -28000, 0, 700) == D::Up);
    // Deliberate horizontal movement still adjusts menu values.
    assert(nav.update(-30000, -1000, 0, 710) == D::Left);
    assert(nav.update(30000, 1000, 0, 720) == D::Right);
    assert(nav.update(0, 0, 0, 730) == D::None);
    assert(nav.update(11000, 11000, 0, 740) == D::None);
    // D-pad overrides a tilted stick; each cardinal direction is distinct.
    assert(nav.update(30000, 0, MenuNavigation::Down, 750) == D::Down);
    assert(nav.update(30000, 0, MenuNavigation::Up, 760) == D::Up);
    assert(nav.update(0, 30000, MenuNavigation::Left, 770) == D::Left);
    assert(nav.update(0, 30000, MenuNavigation::Right, 780) == D::Right);
    assert(nav.update(0, 0, MenuNavigation::Up | MenuNavigation::Down, 790) == D::None);
    // Dead-zone hysteresis prevents extra presses around the activation edge.
    assert(nav.update(0, 12500, 0, 800) == D::Down);
    assert(nav.update(0, 11000, 0, 810) == D::None);
    assert(nav.update(0, 7000, 0, 820) == D::None);
    assert(nav.update(0, 12500, 0, 830) == D::Down);
    // Unsigned timing also handles SDL's tick counter wrapping.
    MenuNavigation wrap;
    const std::uint32_t nearWrap = UINT32_MAX - 100;
    assert(wrap.update(0, 30000, 0, nearWrap) == D::Down);
    assert(wrap.update(0, 30000, 0, 399) == D::Down);
}
