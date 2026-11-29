#include <cstdio>
#include <string>
#include <cerrno>
#include <fstream>

#include <physfs.h>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include "Campaign.h"

namespace
{
std::string campaignPath()
{
    const char* directory = PHYSFS_getWriteDir();
    return directory ? std::string(directory) + "/campaign.save" : std::string();
}
}

bool loadCampaignStage(int& stage)
{
    const auto path = campaignPath();
    if (path.empty()) return false;
    errno = 0;
    std::FILE* file = std::fopen(path.c_str(), "rb");
    if (!file)
    {
        stage = 0;
        return errno == ENOENT;
    }
    unsigned char record[3]{};
    const auto size = std::fread(record, 1, sizeof(record), file);
    const bool valid = size == 2 && std::feof(file) && record[0] == 1 && record[1] <= campaignLength;
    std::fclose(file);
    if (valid) stage = record[1];
    return valid;
}

bool saveCampaignStage(int stage)
{
    const auto path = campaignPath();
    if (path.empty() || stage < 0 || stage > campaignLength) return false;
    const auto temp = path + ".tmp";
    std::ofstream save(temp, std::ios::binary | std::ios::trunc);
    const char record[] = {1, static_cast<char>(stage)};
    save.write(record, sizeof(record));
    save.close();
    if (!save) return false;
#ifdef _WIN32
    return MoveFileExA(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return std::rename(temp.c_str(), path.c_str()) == 0;
#endif
}
int campaignWins()
{
    int wins = 0;
    return loadCampaignStage(wins) ? wins : 0;
}

bool isSkinUnlocked(BlobSkin skin, int wins)
{
    if (skin == BlobSkin::Classic || skin == BlobSkin::Gradient)
        return true;
    for (int stage = 0; stage < campaignLength && stage < wins; ++stage)
        if (campaignRoster[stage].skin == skin)
            return true;
    return false;
}

BlobSkin unlockedBlobSkin(int savedSkin, int wins)
{
    const auto skin = savedBlobSkin(savedSkin);
    return isSkinUnlocked(skin, wins) ? skin : BlobSkin::Classic;
}
