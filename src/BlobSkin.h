#pragma once

enum class BlobSkin {
    Classic, RedCap, RetiredTrailCrew, GreenCap, GoldCap, VioletCap, RoseGala,
    SunGala, StarGala, ScarletStage, JungleTie, EmberShell, Gradient, Link, Samus, Yoshi, Kirby, CaptainSyrup, Ashley, Ganondorf, Count
};
constexpr int blobSkinCount = static_cast<int>(BlobSkin::Count);
// Yoshi and Kirby are supplied by the sprite sheet, after the procedural costume IDs.
constexpr int costumeCount = static_cast<int>(BlobSkin::Yoshi) - 3;

inline BlobSkin savedBlobSkin(int value)
{
    return value >= 0 && value < blobSkinCount && value != static_cast<int>(BlobSkin::RetiredTrailCrew) ? static_cast<BlobSkin>(value) : BlobSkin::Classic;
}

inline const char* blobSkinSetting(int player)
{
    return player == 0 ? "left_blobby_skin" : "right_blobby_skin";
}

inline const char* blobBellySetting(int player)
{
    return player == 0 ? "left_blobby_belly" : "right_blobby_belly";
}

inline const char* blobOutlineSetting(int player)
{
    return player == 0 ? "left_blobby_outline" : "right_blobby_outline";
}
