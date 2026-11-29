#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <string>

#include <physfs.h>

#include "Campaign.h"

namespace
{
constexpr int invalid = -2;
constexpr int missing = -1;

std::string campaignPath()
{
    const char* directory = PHYSFS_getWriteDir();
    return directory ? std::string(directory) + "/campaign.save" : std::string();
}

int readCheckpoint(const std::string& path, bool legacy)
{
    std::FILE* file = std::fopen(path.c_str(), "rb");
    if (!file)
        return errno == ENOENT ? missing : invalid;

    unsigned char data[4]{};
    const auto length = std::fread(data, 1, sizeof(data), file);
    const bool complete = std::feof(file) && !std::ferror(file);
    std::fclose(file);

    if (!complete || data[1] > campaignLength)
        return invalid;
    if (legacy)
        return length == 2 && data[0] == 1 ? data[1] : invalid;
    return length == 3 && data[0] == 2 && data[2] == (data[1] ^ 0xff) ? data[1] : invalid;
}

struct Checkpoints
{
    explicit Checkpoints(const std::string& path)
        : first(readCheckpoint(path + ".a", false)),
          second(readCheckpoint(path + ".b", false)),
          legacy(readCheckpoint(path, true)),
          pending(readCheckpoint(path + ".tmp", true))
    {
    }

    int progress() const
    {
        int stage = std::max({first, second, legacy});
        // A complete next checkpoint can survive a failed replacement in older builds.
        if (legacy >= missing && pending == std::max(0, legacy) + 1)
            stage = std::max(stage, pending);
        if (stage == missing && (first == invalid || second == invalid || legacy == invalid))
            return invalid;
        return stage;
    }

    int first;
    int second;
    int legacy;
    int pending;
};
}

bool loadCampaignStage(int& stage)
{
    const auto path = campaignPath();
    if (path.empty()) return false;

    const int saved = Checkpoints(path).progress();
    if (saved == invalid) return false;
    stage = std::max(0, saved);
    return true;
}

bool saveCampaignStage(int stage)
{
    const auto path = campaignPath();
    if (path.empty() || stage < 0 || stage > campaignLength) return false;

    const Checkpoints saved(path);
    if (saved.progress() >= stage) return true;

    // Write only the older slot so a failed write leaves the latest checkpoint intact.
    const auto destination = path + (saved.first <= saved.second ? ".a" : ".b");
    std::FILE* file = std::fopen(destination.c_str(), "wb");
    if (!file) return false;

    const unsigned char record[] = {2, static_cast<unsigned char>(stage),
        static_cast<unsigned char>(stage ^ 0xff)};
    const bool wrote = std::fwrite(record, 1, sizeof(record), file) == sizeof(record);
    const bool closed = std::fclose(file) == 0;
    return wrote && closed && readCheckpoint(destination, false) == stage;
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
