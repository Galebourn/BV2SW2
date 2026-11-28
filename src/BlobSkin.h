#pragma once

enum class BlobSkin { Classic, RedCap, TrailCrew };

inline BlobSkin savedBlobSkin(int value)
{
    switch (value)
    {
        case 1: return BlobSkin::RedCap;
        case 2: return BlobSkin::TrailCrew;
        default: return BlobSkin::Classic;
    }
}

inline const char* blobSkinSetting(int player)
{
    return player == 0 ? "left_blobby_skin" : "right_blobby_skin";
}
