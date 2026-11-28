#pragma once

enum class BlobSkin {
    Classic, RedCap, TrailCrew, GreenCap, GoldCap, VioletCap, RoseGala,
    SunGala, StarGala, ScarletStage, JungleTie, EmberShell, Gradient, Link, Samus, Count
};
constexpr int blobSkinCount = static_cast<int>(BlobSkin::Count);
constexpr int costumeCount = blobSkinCount - 2;

inline BlobSkin savedBlobSkin(int value)
{
    return value >= 0 && value < blobSkinCount ? static_cast<BlobSkin>(value) : BlobSkin::Classic;
}

inline const char* blobSkinSetting(int player)
{
    return player == 0 ? "left_blobby_skin" : "right_blobby_skin";
}

inline const char* blobBellySetting(int player)
{
    return player == 0 ? "left_blobby_belly" : "right_blobby_belly";
}
