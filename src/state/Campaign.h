#pragma once

#include "BlobSkin.h"

struct CampaignOpponent
{
    const char* name;
    BlobSkin skin;
    int weakness;
};

constexpr CampaignOpponent campaignRoster[] = {
    {"Mario", BlobSkin::RedCap, 25},
    {"Luigi", BlobSkin::GreenCap, 23},
    {"Yoshi", BlobSkin::Yoshi, 21},
    {"Peach", BlobSkin::RoseGala, 19},
    {"Daisy", BlobSkin::SunGala, 17},
    {"Rosalina", BlobSkin::StarGala, 15},
    {"Wario", BlobSkin::GoldCap, 14},
    {"Waluigi", BlobSkin::VioletCap, 13},
    {"Captain Syrup", BlobSkin::CaptainSyrup, 12},
    {"Ashley", BlobSkin::Ashley, 11},
    {"Pauline", BlobSkin::ScarletStage, 10},
    {"DK", BlobSkin::JungleTie, 8},
    {"Bowser", BlobSkin::EmberShell, 6},
    {"Kirby", BlobSkin::Kirby, 5},
    {"Samus", BlobSkin::Samus, 3},
    {"Link", BlobSkin::Link, 1},
    {"Ganondorf", BlobSkin::Ganondorf, 0},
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
