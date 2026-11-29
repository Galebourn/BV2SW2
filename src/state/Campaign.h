#pragma once

#include "BlobSkin.h"

struct CampaignOpponent
{
    const char* name;
    BlobSkin skin;
    int weakness;
    const char* background;
};

constexpr CampaignOpponent campaignRoster[] = {
    {"Mario", BlobSkin::RedCap, 25, "backgrounds/fountain-beach.bmp"},
    {"Luigi", BlobSkin::GreenCap, 23, "backgrounds/fountain-beach.bmp"},
    {"Yoshi", BlobSkin::Yoshi, 21, "backgrounds/lagoon.bmp"},
    {"Peach", BlobSkin::RoseGala, 19, "backgrounds/harbor-island.bmp"},
    {"Daisy", BlobSkin::SunGala, 17, "backgrounds/harbor-island.bmp"},
    {"Rosalina", BlobSkin::StarGala, 15, "backgrounds/harbor-island.bmp"},
    {"Wario", BlobSkin::GoldCap, 14, "backgrounds/sunset.bmp"},
    {"Waluigi", BlobSkin::VioletCap, 13, "backgrounds/sunset.bmp"},
    {"Captain Syrup", BlobSkin::CaptainSyrup, 12, "backgrounds/sunset.bmp"},
    {"Ashley", BlobSkin::Ashley, 11, "backgrounds/sunset.bmp"},
    {"Pauline", BlobSkin::ScarletStage, 10, "backgrounds/jungle-island.bmp"},
    {"DK", BlobSkin::JungleTie, 8, "backgrounds/jungle-island.bmp"},
    {"Bowser", BlobSkin::EmberShell, 6, "backgrounds/moonlight.bmp"},
    {"Kirby", BlobSkin::Kirby, 5, "backgrounds/strand2.bmp"},
    {"Samus", BlobSkin::Samus, 3, "backgrounds/violet-spire.bmp"},
    {"Link", BlobSkin::Link, 1, "backgrounds/palm-shore.bmp"},
    {"Ganondorf", BlobSkin::Ganondorf, 0, "backgrounds/moonlight.bmp"},
};
constexpr const char* campaignRules = "campaign.lua";
constexpr const char* campaignNameSetting = "campaign_blob_name";
constexpr unsigned campaignNameLimit = 15;
constexpr int campaignLength = sizeof(campaignRoster) / sizeof(campaignRoster[0]);

bool loadCampaignStage(int& stage);
bool saveCampaignStage(int stage);

int campaignWins();
bool isSkinUnlocked(BlobSkin skin, int wins);
BlobSkin unlockedBlobSkin(int savedSkin, int wins);
