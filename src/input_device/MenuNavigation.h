#pragma once

#include <cstdint>
#include <cstdlib>

// Gameplay reads the original axes. Menu focus consumes one press per gesture.
class MenuNavigation
{
public:
    enum class Direction { None, Up, Down, Left, Right };
    enum Dpad { Left = 1, Up = 2, Right = 4, Down = 8 };

    Direction update(int x, int y, unsigned dpad, std::uint32_t now, bool repeatSlider = false)
    {
        const int ax = std::abs(x), ay = std::abs(y);
        if (!dpad && ax < 8000 && ay < 8000)
        {
            if (!neutral)
            {
                neutral = true;
                neutralSince = now;
            }
            return Direction::None;
        }

        if (held != Direction::None && neutral && now - neutralSince >= 35u)
            held = Direction::None;
        neutral = false;

        Direction current = Direction::None;
        if (dpad)
        {
            const int dy = !!(dpad & Down) - !!(dpad & Up);
            const int dx = !!(dpad & Right) - !!(dpad & Left);
            if (dy) current = dy > 0 ? Direction::Down : Direction::Up;
            else if (dx) current = dx > 0 ? Direction::Right : Direction::Left;
        }
        else if (ax >= 12000 || ay >= 12000)
            current = ay >= ax ? (y < 0 ? Direction::Up : Direction::Down)
                              : (x < 0 ? Direction::Left : Direction::Right);

        if (held == Direction::None && current != Direction::None)
        {
            held = current;
            lastPulse = now;
            repeating = false;
            return held;
        }

        // Holding a horizontal direction can adjust an active slider.
        if (repeatSlider && current == held &&
            (held == Direction::Left || held == Direction::Right) &&
            now - lastPulse >= (repeating ? 75u : 400u))
        {
            lastPulse = now;
            repeating = true;
            return held;
        }
        return Direction::None;
    }

private:
    Direction held = Direction::None;
    std::uint32_t lastPulse = 0;
    std::uint32_t neutralSince = 0;
    bool neutral = true;
    bool repeating = false;
};
