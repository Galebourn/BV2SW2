/*=============================================================================
Blobby Volley 2
Copyright (C) 2006 Jonathan Sieber (jonathan_sieber@yahoo.de)
Copyright (C) 2006 Daniel Knobe (daniel-knobe@web.de)

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
=============================================================================*/

/* header include */
#include "OptionsState.h"
#include "Campaign.h"
#include "input_device/SwitchNameKeyboard.h"

/* includes */
#include <algorithm>
#include <sstream>
#include <string>

#include "State.h"
#include "RenderManager.h"
#include "InputManager.h"
#include "SpeedController.h"
#include "SoundManager.h"
#include "BlobbyApp.h"
#include "Blood.h"
#include "IMGUI.h"
#include "FileSystem.h"

/* implementation */
OptionState::OptionState() = default;
OptionState::~OptionState() = default;

void OptionState::init()
{
	mOptionConfig.loadFile("config.xml");
	mPlayerOptions[LEFT_PLAYER] = 0;
	mPlayerOptions[RIGHT_PLAYER] = 0;
	std::string leftScript = mOptionConfig.getString("left_script_name");
	std::string rightScript = mOptionConfig.getString("right_script_name");

	mScriptNames = FileSystem::getSingleton().enumerateFiles("scripts", ".lua");

	// hack. we cant use something like push_front, though
	mScriptNames.emplace_back("Human");
	std::swap(mScriptNames[0], mScriptNames[mScriptNames.size() - 1]);

	for(unsigned int i = 0; i < mScriptNames.size(); ++i)
	{
		if (mScriptNames[i] == leftScript)
			mPlayerOptions[LEFT_PLAYER] = i;
		if (mScriptNames[i] == rightScript)
			mPlayerOptions[RIGHT_PLAYER] = i;
	}

	if (mOptionConfig.getBool("left_player_human"))
		mPlayerOptions[LEFT_PLAYER] = 0;
	if (mOptionConfig.getBool("right_player_human"))
		mPlayerOptions[RIGHT_PLAYER] = 0;

	mPlayerName[LEFT_PLAYER] = mOptionConfig.getString("left_player_name");
	mPlayerName[RIGHT_PLAYER] = mOptionConfig.getString("right_player_name");
	mPlayerNamePosition[RIGHT_PLAYER] = 0;
	mPlayerNamePosition[LEFT_PLAYER] = 0;

	mBotStrength[LEFT_PLAYER] = mOptionConfig.getInteger("left_script_strength");
	mBotStrength[RIGHT_PLAYER] = mOptionConfig.getInteger("right_script_strength");
}

void OptionState::save()
{
	if (mPlayerOptions[LEFT_PLAYER] == 0)
	{
		mOptionConfig.setBool("left_player_human", true);
	}
	else
	{
		mOptionConfig.setBool("left_player_human", false);
		mOptionConfig.setString("left_script_name", mScriptNames[mPlayerOptions[LEFT_PLAYER]]);
	}

	if (mPlayerOptions[RIGHT_PLAYER] == 0)
	{
		mOptionConfig.setBool("right_player_human", true);
	}
	else
	{
		mOptionConfig.setBool("right_player_human", false);
		mOptionConfig.setString("right_script_name", mScriptNames[mPlayerOptions[RIGHT_PLAYER]]);
	}
	mOptionConfig.setString("left_player_name", mPlayerName[LEFT_PLAYER]);
	mOptionConfig.setString("right_player_name", mPlayerName[RIGHT_PLAYER]);
	mOptionConfig.setInteger("left_script_strength", mBotStrength[LEFT_PLAYER]);
	mOptionConfig.setInteger("right_script_strength", mBotStrength[RIGHT_PLAYER]);
	mOptionConfig.saveFile("config.xml");
}

#ifdef BLOBBY_MODERN_UI
namespace
{
void optionStepper(IMGUI& menu, float x, float y, const std::vector<std::string>& choices,
                   unsigned& selected)
{
    if (choices.empty())
        return;

    if (menu.doButton(menu.getNextId(), Vector2(x, y + 28), "PREV", TF_SMALL_FONT))
        selected = selected == 0 ? choices.size() - 1 : selected - 1;
    if (menu.doButton(menu.getNextId(), Vector2(x + 275, y + 28), "NEXT", TF_SMALL_FONT))
        selected = (selected + 1) % choices.size();

    menu.doText(menu.getNextId(), Vector2(x, y), choices[selected], TF_SMALL_FONT);
    const std::string position = std::to_string(selected + 1) + " / " + std::to_string(choices.size());
    menu.doText(menu.getNextId(), Vector2(x + 160, y + 28), position, TF_SMALL_FONT | TF_ALIGN_CENTER);
}

void skinChoice(IMGUI& menu, float x, BlobSkin& skin, int wins)
{
    const char* names[blobSkinCount] = {
        "CLASSIC", "MARIO", "", "LUIGI", "WARIO", "WALUIGI", "PEACH", "DAISY",
        "ROSALINA", "PAULINE", "DK", "BOWSER", "GRADIENT", "LINK", "SAMUS", "YOSHI", "KIRBY", "CAPTAIN SYRUP", "ASHLEY", "GANONDORF"
    };
    const int selected = static_cast<int>(skin);
    int direction = 0;
    if (menu.doButton(menu.getNextId(), Vector2(x + 72, 162),
                      names[selected], TF_SMALL_FONT | TF_ALIGN_CENTER))
        direction = 1;
    if (menu.doButton(menu.getNextId(), Vector2(x + 190, 162), "PREV", TF_SMALL_FONT))
        direction = -1;
    if (direction == 0)
        return;

    int next = selected;
    do
    {
        next = (next + direction + blobSkinCount) % blobSkinCount;
    } while (!isSkinUnlocked(static_cast<BlobSkin>(next), wins));
    skin = static_cast<BlobSkin>(next);
}

void colorPalette(IMGUI& menu, float x, float y, int& red, int& green, int& blue)
{
    const Color colors[] = {
        {255, 54, 65}, {255, 133, 40}, {255, 218, 53}, {168, 220, 54},
        {50, 213, 123}, {43, 213, 214}, {53, 148, 255}, {84, 83, 230},
        {160, 84, 236}, {244, 84, 164}, {255, 173, 178}, {145, 202, 255},
        {255, 255, 255}, {189, 196, 207}, {110, 124, 145}, {54, 65, 83}
    };
    for (unsigned i = 0; i < sizeof(colors) / sizeof(colors[0]); ++i)
    {
        const Vector2 pos(x + (i % 8) * 43, y + (i / 8) * 40);
        if (menu.doButton(menu.getNextId(), pos, " "))
        {
            red = colors[i].r;
            green = colors[i].g;
            blue = colors[i].b;
        }
        const bool selected = colors[i] == Color(red, green, blue);
        const int border = menu.getNextId();
        if (selected)
            menu.doOverlay(border, pos - Vector2(1, 1), pos + Vector2(24, 24),
                           Color(255, 255, 255), 1.0f);
        const float inset = selected ? 3.0f : 0.0f;
        menu.doOverlay(menu.getNextId(), pos + Vector2(inset, inset), pos + Vector2(23 - inset, 23 - inset),
                       colors[i], 1.0f);
    }
}

void rgbChannels(IMGUI& menu, float x, float y, int& red, int& green, int& blue)
{
    const char* labels[] = {"R", "G", "B"};
    int* channels[] = {&red, &green, &blue};
    for (int i = 0; i < 3; ++i)
    {
        const float row = y + i * 25;
        int& channel = *channels[i];
        float value = channel / 255.0f;
        menu.doText(menu.getNextId(), Vector2(x, row + 6), labels[i], TF_SMALL_FONT);
        menu.doScrollbar(menu.getNextId(), Vector2(x + 25, row), value, 1.0f / 255);
        channel = static_cast<int>(value * 255 + 0.5f);
        menu.doText(menu.getNextId(), Vector2(x + 252, row + 6), std::to_string(channel), TF_SMALL_FONT);
    }
}


}
#endif

void OptionState::step_impl()
{
#ifdef BLOBBY_MODERN_UI
    auto& menu = getIMGUI();
    menu.doCursor();
    menu.doImage(menu.getNextId(), Vector2(400,300), "background");
    menu.doOverlay(menu.getNextId(), Vector2(0,0), Vector2(800,600), Color(8,16,30), 0.92f);
    menu.doText(menu.getNextId(), Vector2(400,20), "PLAYER SETTINGS", TF_ALIGN_CENTER);
    for (int side=0; side<2; ++side)
    {
        const float x = side == 0 ? 32.0f : 432.0f;
        menu.doOverlay(menu.getNextId(), Vector2(x-12,60), Vector2(x+350,315), Color(12,24,48), 0.94f);
        menu.doOverlay(menu.getNextId(), Vector2(x-12,60), Vector2(x+350,63), side == 0 ? Color(80,145,255) : Color(255,100,140), 1.0f);
        menu.doText(menu.getNextId(), Vector2(x,68), side == 0 ? "PLAYER 1" : "PLAYER 2", TF_SMALL_FONT);
#ifdef BLOBBY_SWITCH2
        const std::string nameLabel = mPlayerName[side].empty() ? "ENTER NAME" : mPlayerName[side];
        if (menu.doButton(menu.getNextId(), Vector2(x,88), nameLabel, TF_SMALL_FONT))
        {
            getInputMgr().controllers().stopAll();
            const auto result = editSwitchName(mPlayerName[side],
                side == LEFT_PLAYER ? "Player 1 name" : "Player 2 name", 13);
            mNameKeyboardUnavailable = result == SwitchKeyboardResult::Unavailable;
        }
#else
        menu.doEditbox(menu.getNextId(), Vector2(x,88), 13, mPlayerName[side], mPlayerNamePosition[side]);
#endif
        menu.doText(menu.getNextId(), Vector2(x,134), "HUMAN / BOT", TF_SMALL_FONT);
        optionStepper(menu, x, 168, mScriptNames, mPlayerOptions[side]);
        menu.doText(menu.getNextId(), Vector2(x,230), TextManager::OP_DIFFICULTY, TF_SMALL_FONT);
        float strength = 1.0f - mBotStrength[side] / 25.0f;
        menu.doScrollbar(menu.getNextId(), Vector2(x,260), strength);
        mBotStrength[side] = static_cast<unsigned>((1.0f-strength)*25.0f+0.5f);
        menu.doText(menu.getNextId(), Vector2(x+225,265), strength>0.66f ? TextManager::OP_STRONG : (strength>0.33f ? TextManager::OP_MEDIUM : TextManager::OP_WEAK), TF_SMALL_FONT);
    }
#ifdef BLOBBY_SWITCH2
    if (mNameKeyboardUnavailable)
        menu.doText(menu.getNextId(), Vector2(400,465), "COULD NOT OPEN KEYBOARD", TF_SMALL_FONT | TF_ALIGN_CENTER);
#endif
    menu.doText(menu.getNextId(), Vector2(32,345), "MORE SETTINGS", TF_SMALL_FONT);
    if (menu.doButton(menu.getNextId(), Vector2(32,378), TextManager::OP_INPUT_OP, TF_SMALL_FONT))
    { save(); switchState(new ControllerSetupState()); }
    if (menu.doButton(menu.getNextId(), Vector2(295,378), TextManager::OP_GFX_OP, TF_SMALL_FONT))
    { save(); switchState(new GraphicOptionsState()); }
    if (menu.doButton(menu.getNextId(), Vector2(558,378), TextManager::OP_MISC, TF_SMALL_FONT))
    { save(); switchState(new MiscOptionsState()); }
    if (menu.doButton(menu.getNextId(), Vector2(280,520), TextManager::LBL_OK, TF_ALIGN_CENTER))
    { save(); switchState(new MainMenuState()); }
    if (menu.doButton(menu.getNextId(), Vector2(520,520), TextManager::LBL_CANCEL, TF_ALIGN_CENTER))
        switchState(new MainMenuState());
    return;
#endif
	const int MAX_BOT_DELAY = 25;		// 25 frames = 0.33s (gamespeed: normal)

	IMGUI& imgui = getIMGUI();
	imgui.doCursor();
	imgui.doImage(GEN_ID, Vector2(400.0, 300.0), "background");
	imgui.doOverlay(GEN_ID, Vector2(0.0, 0.0), Vector2(800.0, 600.0));

	imgui.doEditbox(GEN_ID, Vector2(5.0, 10.0), 15, mPlayerName[LEFT_PLAYER], mPlayerNamePosition[LEFT_PLAYER]);
	imgui.doEditbox(GEN_ID, Vector2(425.0, 10.0), 15, mPlayerName[RIGHT_PLAYER], mPlayerNamePosition[RIGHT_PLAYER]);

	imgui.doSelectbox(GEN_ID, Vector2(5.0, 50.0), Vector2(375.0, 300.0), mScriptNames, mPlayerOptions[LEFT_PLAYER]);
	imgui.doSelectbox(GEN_ID, Vector2(425.0, 50.0), Vector2(795.0, 300.0), mScriptNames, mPlayerOptions[RIGHT_PLAYER]);

	imgui.doText(GEN_ID, Vector2(400, 310.0), TextManager::OP_DIFFICULTY, TF_ALIGN_CENTER );

	float f = 1.f - (float)mBotStrength[0] / MAX_BOT_DELAY;
	imgui.doScrollbar(GEN_ID, Vector2(15.0, 350.0), f);
	mBotStrength[0] = static_cast<unsigned int> ((1.f-f) * MAX_BOT_DELAY + 0.5f);
	imgui.doText(GEN_ID, Vector2(235.0, 350.0), f > 0.66 ? TextManager::OP_STRONG :
												(f > 0.33 ? TextManager::OP_MEDIUM:
												TextManager::OP_WEAK));

	f = 1.f - (float)mBotStrength[1] / MAX_BOT_DELAY;
	imgui.doScrollbar(GEN_ID, Vector2(440.0, 350.0), f);
	mBotStrength[1] = static_cast<unsigned int> ((1.f - f) * MAX_BOT_DELAY + 0.5f);
	imgui.doText(GEN_ID, Vector2(660.0, 350.0), f > 0.66 ? TextManager::OP_STRONG :
												(f > 0.33 ? TextManager::OP_MEDIUM:
												TextManager::OP_WEAK));

	if (imgui.doButton(GEN_ID, Vector2(40.0, 390.0), TextManager::OP_INPUT_OP))
	{
		save();
		switchState(new InputOptionsState());
	}

	if (imgui.doButton(GEN_ID, Vector2(40.0, 430.0), TextManager::OP_GFX_OP))
	{
		save();
		switchState(new GraphicOptionsState());
	}
	if (imgui.doButton(GEN_ID, Vector2(40.0, 470.0), TextManager::OP_MISC))
	{
		save();
		switchState(new MiscOptionsState());
	}

	if (imgui.doButton(GEN_ID, Vector2(224.0, 530.0), TextManager::LBL_OK))
	{
		save();
		switchState(new MainMenuState());
	}
	if (imgui.doButton(GEN_ID, Vector2(424.0, 530.0), TextManager::LBL_CANCEL))
	{
		switchState(new MainMenuState());
	}
}

const char* OptionState::getStateName() const
{
	return "OptionState";
}

GraphicOptionsState::GraphicOptionsState() = default;

void GraphicOptionsState::init()
{
    mCampaignWins = campaignWins();
	mOptionConfig.loadFile("config.xml");
	mFullscreen = mOptionConfig.getBool("fullscreen");
	mRenderer = mOptionConfig.getString("device");
	mR1 = mOptionConfig.getInteger("left_blobby_color_r");
	mG1 = mOptionConfig.getInteger("left_blobby_color_g");
	mB1 = mOptionConfig.getInteger("left_blobby_color_b");
	mR2 = mOptionConfig.getInteger("right_blobby_color_r");
	mG2 = mOptionConfig.getInteger("right_blobby_color_g");
	mB2 = mOptionConfig.getInteger("right_blobby_color_b");
	mLeftMorphing = mOptionConfig.getBool("left_blobby_oscillate");
	mRightMorphing = mOptionConfig.getBool("right_blobby_oscillate");
	mShowShadow = mOptionConfig.getBool("show_shadow");
    mDisplayMode=getApp().getRenderManager().getDisplayMode();
    mOriginalDisplayMode=mDisplayMode;
    for (int side = 0; side < 2; ++side)
    {
        mOutlines[side] = mOptionConfig.getBool(blobOutlineSetting(side));
        mSkins[side] = unlockedBlobSkin(mOptionConfig.getInteger(blobSkinSetting(side)), mCampaignWins);
        mBellies[side] = Color(static_cast<unsigned>(mOptionConfig.getInteger(blobBellySetting(side), 0xff9435)));
    }
}

GraphicOptionsState::~GraphicOptionsState() = default;

void GraphicOptionsState::save()
{
#if BLOBBY_ON_DESKTOP
	if ((mOptionConfig.getBool("fullscreen") != mFullscreen) ||	(mOptionConfig.getString("device") != mRenderer))
	{
		mOptionConfig.setBool("fullscreen", mFullscreen);
		mOptionConfig.setString("device", mRenderer);
		getApp().setupRenderManager(mOptionConfig);
	}
#endif

	getApp().getRenderManager().showShadow(mShowShadow);
	mOptionConfig.setBool("show_shadow", mShowShadow);

	mOptionConfig.setInteger("left_blobby_color_r", mR1);
	mOptionConfig.setInteger("left_blobby_color_g", mG1);
	mOptionConfig.setInteger("left_blobby_color_b", mB1);
	mOptionConfig.setInteger("right_blobby_color_r", mR2);
	mOptionConfig.setInteger("right_blobby_color_g", mG2);
	mOptionConfig.setInteger("right_blobby_color_b", mB2);
	mOptionConfig.setBool("left_blobby_oscillate", mLeftMorphing);
	mOptionConfig.setBool("right_blobby_oscillate", mRightMorphing);

	for (int side = 0; side < 2; ++side)
    {
        mOptionConfig.setBool(blobOutlineSetting(side), mOutlines[side]);
        getApp().getRenderManager().setBlobOutline(side, mOutlines[side]);
        mOptionConfig.setInteger(blobSkinSetting(side), static_cast<int>(mSkins[side]));
        mOptionConfig.setInteger(blobBellySetting(side), mBellies[side].toInt());
        const Color top = side == LEFT_PLAYER ? Color(mR1, mG1, mB1) : Color(mR2, mG2, mB2);
        getApp().getRenderManager().setBlobSkin(side, mSkins[side], top, mBellies[side]);
    }
    mOptionConfig.setInteger("display_mode",mDisplayMode);
    mOptionConfig.saveFile("config.xml");
}

#ifdef BLOBBY_MODERN_UI
void GraphicOptionsState::openColorPicker(int player, bool belly)
{
    mColorPlayer = player;
    mBellyPicker = belly;
    mWheelDrag = 0;
    mOriginalPickerColor = belly ? mBellies[player] :
        player == LEFT_PLAYER ? Color(mR1, mG1, mB1) : Color(mR2, mG2, mB2);
    mPicker = toColorWheel(mOriginalPickerColor);
    getIMGUI().resetSelection();
}

void GraphicOptionsState::stepColorPicker()
{
    auto& ui = getIMGUI();
    const Vector2 center(220, 294);
    const Vector2 pointer = getInputMgr().position() - center;
    if (getInputMgr().click())
    {
        const float distance = std::sqrt(pointer.x * pointer.x + pointer.y * pointer.y);
        if (distance >= colorWheelInnerRadius && distance <= colorWheelRadius)
            mWheelDrag = 1;
        else if (std::abs(pointer.x) <= colorSquareHalf && std::abs(pointer.y) <= colorSquareHalf)
            mWheelDrag = 2;
    }
    if (getInputMgr().unclick())
        mWheelDrag = 0;
    if (mWheelDrag == 1)
        mPicker.hue = wheelHue(pointer.x, pointer.y);
    if (mWheelDrag == 2)
    {
        mPicker.saturation = colorUnit((pointer.x + colorSquareHalf) / (2 * colorSquareHalf));
        mPicker.value = colorUnit((colorSquareHalf - pointer.y) / (2 * colorSquareHalf));
    }

    ui.doText(GEN_ID, Vector2(400, 74), mColorPlayer == LEFT_PLAYER ? "PLAYER 1" : "PLAYER 2", TF_ALIGN_CENTER);
    const char* target = mSkins[mColorPlayer] != BlobSkin::Gradient ? "BLOB COLOR" :
                         mBellyPicker ? "BELLY COLOR" : "TOP COLOR";
    ui.doText(GEN_ID, Vector2(400, 114), target, TF_SMALL_FONT | TF_ALIGN_CENTER);
    float hue = mPicker.hue / 360.0f;
    ui.doText(GEN_ID, Vector2(66, 432), "HUE", TF_SMALL_FONT);
    ui.doScrollbar(GEN_ID, Vector2(116, 426), hue, 1.0f / 360);
    if (std::abs(hue * 360 - mPicker.hue) > 0.01f)
        mPicker.hue = hue * 359.999f;

    const Color wheel = wheelColor(mPicker);
    int r = wheel.r, g = wheel.g, b = wheel.b;
    colorPalette(ui, 430, 140, r, g, b);
    rgbChannels(ui, 440, 222, r, g, b);
    const Color selected(r, g, b);
    if (selected != wheel)
        mPicker = toColorWheel(selected);
    ui.doColorWheel(center, mPicker.hue, mPicker.saturation, mPicker.value);
    ui.doOverlay(GEN_ID, Vector2(465, 325), Vector2(675, 360), selected, 1);

    const int player = mColorPlayer;
    const Color originalTop = player == LEFT_PLAYER ? Color(mR1, mG1, mB1) : Color(mR2, mG2, mB2);
    ui.doBlob(GEN_ID, Vector2(568, 430), mBellyPicker ? originalTop : selected,
              mSkins[player], mBellyPicker ? selected : mBellies[player], mOutlines[player]);

    const bool done = ui.doButton(GEN_ID, Vector2(460, 510), "DONE", TF_SMALL_FONT);
    const bool cancel = ui.doButton(GEN_ID, Vector2(600, 510), TextManager::LBL_CANCEL, TF_SMALL_FONT);
    if (done || cancel)
    {
        const Color color = cancel ? mOriginalPickerColor : selected;
        if (mBellyPicker)
            mBellies[mColorPlayer] = color;
        else if (mColorPlayer == LEFT_PLAYER)
        { mR1 = color.r; mG1 = color.g; mB1 = color.b; }
        else
        { mR2 = color.r; mG2 = color.g; mB2 = color.b; }
        mColorPlayer = -1;
        ui.resetSelection();
    }
}

void GraphicOptionsState::stepConsoleGraphics()
{
    auto& ui = getIMGUI();
    if (mColorPlayer >= 0)
    {
        stepColorPicker();
        return;
    }
    ui.doText(GEN_ID, Vector2(34, 12), "DISPLAY MODE", TF_SMALL_FONT);
    const char* modes[] = {"STRETCHED", "ORIGINAL + FRAMES", "ORIGINAL + BLACK BORDERS"};
    if (ui.doButton(GEN_ID, Vector2(430, 38), modes[mDisplayMode], TF_SMALL_FONT))
    {
        mDisplayMode = (mDisplayMode + 1) % 3;
        getApp().getRenderManager().setDisplayMode(mDisplayMode);
    }
    if (ui.doButton(GEN_ID, Vector2(34, 38), mShowShadow ? "SHADOW: ON" : "SHADOW: OFF", TF_SMALL_FONT))
        mShowShadow = !mShowShadow;

    for (int side = 0; side < 2; ++side)
    {
        const float x = side == LEFT_PLAYER ? 34 : 434;
        ui.doOverlay(GEN_ID, Vector2(x-12,100), Vector2(x+344,494), Color(12,24,48), 0.93f);
        ui.doText(GEN_ID, Vector2(x+156,112), side == LEFT_PLAYER ? "PLAYER 1" : "PLAYER 2", TF_ALIGN_CENTER);
        skinChoice(ui, x, mSkins[side], mCampaignWins);
        const bool gradient = mSkins[side] == BlobSkin::Gradient;
        const bool classic = mSkins[side] == BlobSkin::Classic;
        if (gradient || classic)
        {
            if (ui.doButton(GEN_ID, Vector2(x, 210), gradient ? "TOP COLOR" : "COLOR PICKER", TF_SMALL_FONT))
            {
                openColorPicker(side, false);
                return;
            }
            if (gradient && ui.doButton(GEN_ID, Vector2(x+180, 210), "BELLY COLOR", TF_SMALL_FONT))
            {
                openColorPicker(side, true);
                return;
            }
        }
        if (ui.doButton(GEN_ID, Vector2(x, 260), mOutlines[side] ? "OUTLINE: ON" : "OUTLINE: OFF", TF_SMALL_FONT))
            mOutlines[side] = !mOutlines[side];

        bool& morphing = side == LEFT_PLAYER ? mLeftMorphing : mRightMorphing;
        if (classic && ui.doButton(GEN_ID, Vector2(x+180, 260),
                                   morphing ? "MORPH: ON" : "MORPH: OFF", TF_SMALL_FONT))
            morphing = !morphing;
        const Color top = side == LEFT_PLAYER ? Color(mR1, mG1, mB1) : Color(mR2, mG2, mB2);
        const Color preview = classic && morphing ? getApp().getRenderManager().getOscillationColor() : top;
        ui.doBlob(GEN_ID, Vector2(x+156, 386), preview, mSkins[side], mBellies[side], mOutlines[side]);
    }
    if (ui.doButton(GEN_ID, Vector2(224, 530), TextManager::LBL_OK))
    {
        save();
        switchState(new OptionState());
    }
    if (ui.doButton(GEN_ID, Vector2(424, 530), TextManager::LBL_CANCEL))
    {
        getApp().getRenderManager().setDisplayMode(mOriginalDisplayMode);
        switchState(new OptionState());
    }
}
#endif

void GraphicOptionsState::step_impl()
{
    auto& imgui = getIMGUI();
    imgui.doCursor();
    imgui.doImage(GEN_ID, Vector2(400, 300), "background");
    imgui.doOverlay(GEN_ID, Vector2(0, 0), Vector2(800, 600));

#ifdef BLOBBY_MODERN_UI
    stepConsoleGraphics();
    return;
#endif
#if BLOBBY_ON_DESKTOP
	imgui.doText(GEN_ID, Vector2(34.0, 10.0), TextManager::OP_VIDEO);

	if (imgui.doButton(GEN_ID, Vector2(34.0, 40.0), TextManager::OP_FULLSCREEN))
		mFullscreen = true;
	if (imgui.doButton(GEN_ID, Vector2(34.0, 70.0), TextManager::OP_WINDOW))
		mFullscreen = false;
	if (mFullscreen)
		imgui.doImage(GEN_ID, Vector2(18.0, 52.0), "gfx/pfeil_rechts.bmp");
	else
		imgui.doImage(GEN_ID, Vector2(18.0, 82.0), "gfx/pfeil_rechts.bmp");
#endif
#if HAVE_LIBGL
	imgui.doText(GEN_ID, Vector2(444.0, 10.0), TextManager::OP_RENDER_DEVICE);
	if (imgui.doButton(GEN_ID, Vector2(444.0, 40.0), "OpenGL"))
		mRenderer = "OpenGL";
	if (imgui.doButton(GEN_ID, Vector2(444.0, 70.0), "SDL"))
		mRenderer = "SDL";
	if (mRenderer == "OpenGL")
		imgui.doImage(GEN_ID, Vector2(428.0, 52.0), "gfx/pfeil_rechts.bmp");
	else
		imgui.doImage(GEN_ID, Vector2(428.0, 82.0), "gfx/pfeil_rechts.bmp");
#endif
	float heightOfElement = 110.0;

#if BLOBBY_ON_MOBILE && !defined(BLOBBY_MODERN_UI)
	heightOfElement = 10.0;
#endif

	imgui.doText(GEN_ID, Vector2(34.0, heightOfElement), TextManager::OP_SHOW_SHADOW);
	heightOfElement += 30;
	if (imgui.doButton(GEN_ID, Vector2(72.0, heightOfElement), TextManager::LBL_YES))
		mShowShadow = true;
	if (imgui.doButton(GEN_ID, Vector2(220.0, heightOfElement), TextManager::LBL_NO))
		mShowShadow = false;
	if (mShowShadow)
		imgui.doImage(GEN_ID, Vector2(54.0, heightOfElement + 13.0), "gfx/pfeil_rechts.bmp");
	else
		imgui.doImage(GEN_ID, Vector2(204.0, heightOfElement + 13.0), "gfx/pfeil_rechts.bmp");

#if BLOBBY_ON_MOBILE && !defined(BLOBBY_MODERN_UI)
	float standardLineHeight = 50.0;
#else
	float standardLineHeight = 30.0;
#endif

	heightOfElement += standardLineHeight;

	//Blob colors:
	imgui.doText(GEN_ID, Vector2(400.0, heightOfElement), TextManager::OP_BLOB_COLORS, TF_ALIGN_CENTER);
	heightOfElement += 40.0;

	float playerColorSettingsHeight = heightOfElement;

	//left blob:
	imgui.doText(GEN_ID, Vector2(34.0, heightOfElement), TextManager::OP_LEFT_PLAYER);


	heightOfElement += standardLineHeight;

	{
		imgui.doText(GEN_ID, Vector2(34.0, heightOfElement), TextManager::OP_RED);
		float r1 = (float)mR1/255;
		imgui.doScrollbar(GEN_ID, Vector2(160.0, heightOfElement), r1);
		mR1 = (int)(r1*255);
	}

	heightOfElement += standardLineHeight;

	{
		imgui.doText(GEN_ID, Vector2(34.0, heightOfElement), TextManager::OP_GREEN);
		float g1 = (float)mG1/255;
		imgui.doScrollbar(GEN_ID, Vector2(160.0, heightOfElement), g1);
		mG1 = (int)(g1*255);
	}

	heightOfElement += standardLineHeight;

	{
		imgui.doText(GEN_ID, Vector2(34.0, heightOfElement), TextManager::OP_BLUE);
		float b1 = (float)mB1/255;
		imgui.doScrollbar(GEN_ID, Vector2(160.0, heightOfElement), b1);
		mB1 = (int)(b1*255);
	}
	imgui.doText(GEN_ID, Vector2(34.0, 360), TextManager::OP_MORPHING);
	if (imgui.doButton(GEN_ID, Vector2(72.0, 390), TextManager::LBL_YES))
		mLeftMorphing = true;
	if (imgui.doButton(GEN_ID, Vector2(220.0, 390), TextManager::LBL_NO))
		mLeftMorphing = false;
	if (mLeftMorphing)
		imgui.doImage(GEN_ID, Vector2(54.0, 402.0), "gfx/pfeil_rechts.bmp");
	else
		imgui.doImage(GEN_ID, Vector2(204.0, 402.0), "gfx/pfeil_rechts.bmp");
	//draw left blob:
	{
		float time = float(SDL_GetTicks()) / 1000.0;
		Color ourCol = Color(mR1, mG1, mB1);
		if (mLeftMorphing && mSkins[0] == BlobSkin::Classic)
			ourCol = Color(int((sin(time*2) + 1.0) * 128),
							int((sin(time*4) + 1.0) * 128),
							int((sin(time*3) + 1.0) * 128));
		imgui.doBlob(GEN_ID, Vector2(110, 500), ourCol, mSkins[0], mBellies[0]);
	}

	//right blob:
	heightOfElement = playerColorSettingsHeight;

	imgui.doText(GEN_ID, Vector2(434.0, heightOfElement), TextManager::OP_RIGHT_PLAYER);


	heightOfElement += standardLineHeight;

	{
		imgui.doText(GEN_ID, Vector2(434.0, heightOfElement), TextManager::OP_RED);
		float r2 = (float)mR2/255;
		imgui.doScrollbar(GEN_ID, Vector2(560.0, heightOfElement), r2);
		mR2 = (int)(r2*255);
	}

	heightOfElement += standardLineHeight;

	{
		imgui.doText(GEN_ID, Vector2(434.0, heightOfElement), TextManager::OP_GREEN);
		float g2 = (float)mG2/255;
		imgui.doScrollbar(GEN_ID, Vector2(560.0, heightOfElement), g2);
		mG2 = (int)(g2*255);
	}

	heightOfElement += standardLineHeight;

	{
		imgui.doText(GEN_ID, Vector2(434.0, heightOfElement), TextManager::OP_BLUE);
		float b2 = (float)mB2/255;
		imgui.doScrollbar(GEN_ID, Vector2(560.0, heightOfElement), b2);
		mB2 = (int)(b2*255);
	}
	imgui.doText(GEN_ID, Vector2(434.0, 360), TextManager::OP_MORPHING);
	if (imgui.doButton(GEN_ID, Vector2(472.0, 390), TextManager::LBL_YES))
		mRightMorphing = true;
	if (imgui.doButton(GEN_ID, Vector2(620.0, 390), TextManager::LBL_NO))
		mRightMorphing = false;
	if (mRightMorphing)
		imgui.doImage(GEN_ID, Vector2(454.0, 402.0), "gfx/pfeil_rechts.bmp");
	else
		imgui.doImage(GEN_ID, Vector2(604.0, 402.0), "gfx/pfeil_rechts.bmp");
	//draw right blob:
	{
		float time = float(SDL_GetTicks()) / 1000.0;
		Color ourCol = Color(mR2, mG2, mB2);
		if (mRightMorphing && mSkins[1] == BlobSkin::Classic)
			ourCol = Color(int((cos(time*2) + 1.0) * 128),
							int((cos(time*4) + 1.0) * 128),
							int((cos(time*3) + 1.0) * 128));
		imgui.doBlob(GEN_ID, Vector2(670, 500), ourCol, mSkins[1], mBellies[1]);
	}

	if (imgui.doButton(GEN_ID, Vector2(224.0, 530.0), TextManager::LBL_OK))
	{
		save();
		switchState(new OptionState());
	}
	if (imgui.doButton(GEN_ID, Vector2(424.0, 530.0), TextManager::LBL_CANCEL))
	{
        getApp().getRenderManager().setDisplayMode(mOriginalDisplayMode);
		switchState(new OptionState());
	}
}

const char* GraphicOptionsState::getStateName() const
{
	return "GraphicOptionsState";
}

InputOptionsState::InputOptionsState() = default;
InputOptionsState::~InputOptionsState() = default;

void InputOptionsState::save()
{
	//left data:
	mOptionConfig.setString("left_blobby_device", mLeftDevice);
	mOptionConfig.setInteger("left_blobby_mouse_jumpbutton", mLeftMouseJumpbutton);
	mOptionConfig.setFloat("left_blobby_mouse_sensitivity", mLeftMouseSensitivity);
	mOptionConfig.setString("left_blobby_keyboard_left", mLeftKeyboard[IA_LEFT]);
	mOptionConfig.setString("left_blobby_keyboard_right", mLeftKeyboard[IA_RIGHT]);
	mOptionConfig.setString("left_blobby_keyboard_jump", mLeftKeyboard[IA_JUMP]);
	mOptionConfig.setString("left_blobby_joystick_left", mLeftJoystick[IA_LEFT]);
	mOptionConfig.setString("left_blobby_joystick_right", mLeftJoystick[IA_RIGHT]);
	mOptionConfig.setString("left_blobby_joystick_jump", mLeftJoystick[IA_JUMP]);
	//right data:
	mOptionConfig.setString("right_blobby_device", mRightDevice);
	mOptionConfig.setInteger("right_blobby_mouse_jumpbutton", mRightMouseJumpbutton);
	mOptionConfig.setFloat("right_blobby_mouse_sensitivity", mRightMouseSensitivity);
	mOptionConfig.setString("right_blobby_keyboard_left", mRightKeyboard[IA_LEFT]);
	mOptionConfig.setString("right_blobby_keyboard_right", mRightKeyboard[IA_RIGHT]);
	mOptionConfig.setString("right_blobby_keyboard_jump", mRightKeyboard[IA_JUMP]);
	mOptionConfig.setString("right_blobby_joystick_left", mRightJoystick[IA_LEFT]);
	mOptionConfig.setString("right_blobby_joystick_right", mRightJoystick[IA_RIGHT]);
	mOptionConfig.setString("right_blobby_joystick_jump", mRightJoystick[IA_JUMP]);
	//global data:
	mOptionConfig.setInteger("blobby_touch_type", mBlobbyTouchType);

	mOptionConfig.saveFile("inputconfig.xml");
}

#if BLOBBY_ON_DESKTOP
void InputOptionsState::step_impl()
{
	IMGUI& imgui = getIMGUI();
	imgui.doCursor();
	imgui.doImage(GEN_ID, Vector2(400.0, 300.0), "background");
	imgui.doOverlay(GEN_ID, Vector2(0.0, 0.0), Vector2(800.0, 600.0));

	std::string lastActionKey = getInputMgr().getLastActionKey();

	// left player side:
	handlePlayerInput(LEFT_PLAYER, lastActionKey, mLeftMouseJumpbutton, mLeftKeyboard, mLeftJoystick);

	//right player side:
	handlePlayerInput(RIGHT_PLAYER, lastActionKey, mRightMouseJumpbutton, mRightKeyboard, mRightJoystick);

	//check if a capture window is open, to set all widgets inactive:
	if (!mLeftKeyboard[IA_LEFT].empty() && !mLeftKeyboard[IA_RIGHT].empty() && !mLeftKeyboard[IA_JUMP].empty() && !mLeftJoystick[IA_LEFT].empty() &&
		 !mLeftJoystick[IA_RIGHT].empty() && !mLeftJoystick[IA_JUMP].empty() && mLeftMouseJumpbutton != -1 && !mRightKeyboard[IA_LEFT].empty() &&
		 !mRightKeyboard[IA_RIGHT].empty() && !mRightKeyboard[IA_JUMP].empty() && !mRightJoystick[IA_LEFT].empty() && !mRightJoystick[IA_RIGHT].empty() &&
		 !mRightJoystick[IA_JUMP].empty() && mRightMouseJumpbutton != -1)
	{
		imgui.doCursor(true);
		imgui.doInactiveMode(false);
	}
	else
	{
		imgui.doInactiveMode(true);
		imgui.doCursor(false);
	}

	//Capture dialogs:
	getMouseInput(mLeftMouseJumpbutton, TextManager::OP_JUMPING);

	getKeyboardInput(mLeftKeyboard[IA_LEFT], TextManager::OP_MOVING_LEFT, lastActionKey);
	getKeyboardInput(mLeftKeyboard[IA_RIGHT], TextManager::OP_MOVING_RIGHT, lastActionKey);
	getKeyboardInput(mLeftKeyboard[IA_JUMP], TextManager::OP_JUMPING, lastActionKey);

	getJoystickInput(mLeftJoystick[IA_LEFT], TextManager::OP_MOVING_LEFT);
	getJoystickInput(mLeftJoystick[IA_RIGHT], TextManager::OP_MOVING_RIGHT);
	getJoystickInput(mLeftJoystick[IA_JUMP], TextManager::OP_JUMPING);

	getMouseInput(mRightMouseJumpbutton, TextManager::OP_JUMPING);

	getKeyboardInput(mRightKeyboard[IA_LEFT], TextManager::OP_MOVING_LEFT, lastActionKey);
	getKeyboardInput(mRightKeyboard[IA_RIGHT], TextManager::OP_MOVING_RIGHT, lastActionKey);
	getKeyboardInput(mRightKeyboard[IA_JUMP], TextManager::OP_JUMPING, lastActionKey);

	getJoystickInput(mRightJoystick[IA_LEFT], TextManager::OP_MOVING_LEFT);
	getJoystickInput(mRightJoystick[IA_RIGHT], TextManager::OP_MOVING_RIGHT);
	getJoystickInput(mRightJoystick[IA_JUMP], TextManager::OP_JUMPING);

	if (imgui.doButton(GEN_ID, Vector2(224.0, 530.0), TextManager::LBL_OK))
	{
		save();
		switchState(new OptionState());
	}
	if (imgui.doButton(GEN_ID, Vector2(424.0, 530.0), TextManager::LBL_CANCEL))
	{
		switchState(new OptionState());
	}
}

void InputOptionsState::handlePlayerInput(PlayerSide player, std::string& lastActionKey, int& mouse, std::string keyboard[], std::string joystick[])
{
	IMGUI& imgui = getIMGUI();

	TextManager::STRING p_str = (player == LEFT_PLAYER) ? TextManager::OP_LEFT_PLAYER : TextManager::OP_RIGHT_PLAYER;
	std::string& device = (player == LEFT_PLAYER) ? mLeftDevice : mRightDevice;
	int base_x = (player == LEFT_PLAYER) ? 0 : 400;
	imgui.doText(GEN_ID, Vector2(base_x + 34.0, 10.0), p_str);

	if (imgui.doButton(GEN_ID, Vector2(base_x + 80.0, 60.0), getDeviceName(device)))
	{
		if (device == "mouse")
		{
			device = "keyboard";
		}
		else if (device == "keyboard")
		{
			device = "joystick";
		}
		else if (device == "joystick")
		{
			if (mRightDevice != "mouse" && mLeftDevice != "mouse")
			{
				device = "mouse";
			}
			else
			{
				device = "keyboard";
			}
		}
	}
	//if mouse device is selected:
	if (device == "mouse")
	{
		handleMouseInput(base_x, mouse, player == LEFT_PLAYER ? mLeftMouseSensitivity : mRightMouseSensitivity);
	}
	if ((mouse == -2) && (getInputMgr().getLastMouseButton() == -1))
		mouse = -1;
	//if keyboard device is selected:
	if (device == "keyboard")
	{
		handleKeyboardInput(base_x, lastActionKey, keyboard);
	}
	//if joystick device is selected:
	if (device == "joystick")
	{
		handleJoystickInput(base_x, joystick);
	}
}

void InputOptionsState::handleKeyboardInput(int base_x, std::string& lastActionKey, std::string input[])
{
	auto& imgui = getIMGUI();

	if (imgui.doButton(GEN_ID, Vector2(base_x + 34, 350.0), TextManager::OP_SET_ALL))
		mSetKeyboard = base_x + 1;

	imgui.doText(GEN_ID, Vector2(base_x + 34.0, 120.0), TextManager::OP_LEFT_KEY);
	if (imgui.doButton(GEN_ID, Vector2(base_x + 50, 150.0), std::string("Key ")+input[IA_LEFT]) || mSetKeyboard == base_x + 1)
	{
		lastActionKey = "";
		mOldString = input[IA_LEFT];
		input[IA_LEFT] = "";
	}

	if (mSetKeyboard == base_x + 1)
		mSetKeyboard = base_x + 2;

	if (mSetKeyboard == base_x + 2 && !input[IA_LEFT].empty())
		mSetKeyboard = base_x + 3;

	imgui.doText(GEN_ID, Vector2(base_x + 34.0, 190.0), TextManager::OP_RIGHT_KEY);
	if (imgui.doButton(GEN_ID, Vector2(base_x + 50, 220.0), std::string("Key ")+input[IA_RIGHT]) || mSetKeyboard == base_x + 3)
	{
		lastActionKey = "";
		mOldString = input[IA_RIGHT];
		input[IA_RIGHT] = "";
	}

	if (mSetKeyboard == base_x + 3)
		mSetKeyboard = base_x + 4;

	if (mSetKeyboard == base_x + 4 && !input[IA_RIGHT].empty())
		mSetKeyboard = base_x + 5;

	imgui.doText(GEN_ID, Vector2(base_x + 34.0, 260.0), TextManager::OP_JUMP_KEY );
	if (imgui.doButton(GEN_ID, Vector2(base_x + 50, 290.0), std::string("Key ")+input[IA_JUMP]) || mSetKeyboard == base_x + 5)
	{
		lastActionKey = "";
		mOldString = input[IA_JUMP];
		input[IA_JUMP] = "";
	}

	if (mSetKeyboard == base_x + 5)
		mSetKeyboard = base_x + 6;

	if (mSetKeyboard == base_x + 6 && !input[IA_JUMP].empty())
		mSetKeyboard = 0;
}

void InputOptionsState::handleJoystickInput(int base_x, std::string input[])
{
	auto& imgui = getIMGUI();

	imgui.doText(GEN_ID, Vector2(base_x + 34.0, 120.0), TextManager::OP_LEFT_BUTTON);
	if (imgui.doButton(GEN_ID, Vector2(base_x + 50, 150.0), input[IA_LEFT]))
	{
		mOldString = input[IA_LEFT];
		input[IA_LEFT] = "";
	}
	imgui.doText(GEN_ID, Vector2(base_x + 34.0, 190.0), TextManager::OP_RIGHT_BUTTON);
	if (imgui.doButton(GEN_ID, Vector2(base_x + 50, 220.0), input[IA_RIGHT]))
	{
		mOldString = input[IA_RIGHT];
		input[IA_RIGHT] = "";
	}
	imgui.doText(GEN_ID, Vector2(base_x + 34.0, 260.0), TextManager::OP_JUMP_BUTTON);
	if (imgui.doButton(GEN_ID, Vector2(base_x + 50, 290.0), input[IA_JUMP]))
	{
		mOldString = input[IA_JUMP];
		input[IA_JUMP] = "";
	}
}

void InputOptionsState::handleMouseInput(int base_x, int& input, float& sens)
{
	auto& imgui = getIMGUI();

	imgui.doText(GEN_ID, Vector2(base_x + 34.0, 120.0), TextManager::OP_JUMP_BUTTON);
	std::ostringstream text;
	if (input >= 0)
		text << "Button " << input;
	else
		text << "Button ";
	if (imgui.doButton(GEN_ID, Vector2(base_x + 50, 150.0), text.str()))
	{
		mOldInteger = input;
		input = -2;
	}

	// sensitivity settings
	imgui.doText(GEN_ID, Vector2(base_x + 34.0, 200), /*TextManager::OP_SENSITIVITY*/"SENSITIVITY");
	imgui.doScrollbar(GEN_ID, Vector2(base_x + 50, 240), sens);

}

void InputOptionsState::getInputPrompt(TextManager::STRING prompt, TextManager::STRING input)
{
	auto& imgui = getIMGUI();

	imgui.doOverlay(GEN_ID, Vector2(100.0, 150.0), Vector2(700.0, 450.0));
	imgui.doText(GEN_ID, Vector2(400.0, 250.0), prompt, TF_ALIGN_CENTER);
	imgui.doText(GEN_ID, Vector2(400.0, 300.0), input, TF_ALIGN_CENTER);
}

void InputOptionsState::getMouseInput(int& action, TextManager::STRING input)
{
	// if already set, do nothing
	if(action != -1)
		return;

	getInputPrompt(TextManager::OP_PRESS_MOUSE_BUTTON, input);
	action = getInputMgr().getLastMouseButton();
	if (is_exiting())
		action = mOldInteger;
}

void InputOptionsState::getKeyboardInput(std::string& action, TextManager::STRING input, std::string lastActionKey)
{
	// if already set, do nothing
	if (!action.empty())
		return;

	getInputPrompt(TextManager::OP_PRESS_KEY_FOR, input);
	action = std::move(lastActionKey);
	if (is_exiting())
		action = mOldString;
}

void InputOptionsState::getJoystickInput(std::string& action, TextManager::STRING input)
{
	// if already set, do nothing
	if (!action.empty())
		return;

	getInputPrompt(TextManager::OP_PRESS_BUTTON_FOR, input);
	action = getInputMgr().getLastJoyAction();
	if (is_exiting())
		action = mOldString;

}


TextManager::STRING InputOptionsState::getDeviceName(const std::string& device) const
{
	// dirty hack for languagesupport
	if (device[0] == 'k')
		return TextManager::OP_KEYBOARD;
	else if (device[0] == 'm')
		return TextManager::OP_MOUSE;
	return TextManager::OP_JOYSTICK;
}

#elif (defined __SWITCH__)
void InputOptionsState::step_impl()
{
	IMGUI& imgui = getIMGUI();
	imgui.doCursor();
	imgui.doImage(GEN_ID, Vector2(400.0, 300.0), "background");
	imgui.doOverlay(GEN_ID, Vector2(0.0, 0.0), Vector2(800.0, 600.0));

	std::string lastActionKey = getInputMgr().getLastActionKey();

	// left player side:
	handlePlayerInput(LEFT_PLAYER, mLeftJoystick);

	//right player side:
	handlePlayerInput(RIGHT_PLAYER, mRightJoystick);

	//check if a capture window is open, to set all widgets inactive:
	if ( mLeftJoystick[IA_LEFT] != "" &&
		 mLeftJoystick[IA_RIGHT] != "" && mLeftJoystick[IA_JUMP] != "" && mRightJoystick[IA_LEFT] != "" && mRightJoystick[IA_RIGHT] != "" &&
		 mRightJoystick[IA_JUMP] != "")
	{
		imgui.doInactiveMode(false);
	}
	else
	{
		imgui.doInactiveMode(true);
	}

	//Capture dialogs:
	getJoystickInput(mLeftJoystick[IA_LEFT], TextManager::OP_MOVING_LEFT);
	getJoystickInput(mLeftJoystick[IA_RIGHT], TextManager::OP_MOVING_RIGHT);
	getJoystickInput(mLeftJoystick[IA_JUMP], TextManager::OP_JUMPING);

	getJoystickInput(mRightJoystick[IA_LEFT], TextManager::OP_MOVING_LEFT);
	getJoystickInput(mRightJoystick[IA_RIGHT], TextManager::OP_MOVING_RIGHT);
	getJoystickInput(mRightJoystick[IA_JUMP], TextManager::OP_JUMPING);

	if (imgui.doButton(GEN_ID, Vector2(224.0, 530.0), TextManager::LBL_OK))
	{
		save();
		switchState(new OptionState());
	}
	if (imgui.doButton(GEN_ID, Vector2(424.0, 530.0), TextManager::LBL_CANCEL))
	{
		switchState(new OptionState());
	}
}

void InputOptionsState::handlePlayerInput(PlayerSide player, std::string joystick[])
{
	IMGUI& imgui = getIMGUI();

	TextManager::STRING p_str = (player == LEFT_PLAYER) ? TextManager::OP_LEFT_PLAYER : TextManager::OP_RIGHT_PLAYER;
	std::string& device = (player == LEFT_PLAYER) ? mLeftDevice : mRightDevice;
	int base_x = (player == LEFT_PLAYER) ? 0 : 400;
	imgui.doText(GEN_ID, Vector2(base_x + 34.0, 10.0), p_str);
	handleJoystickInput(base_x, joystick);
}

void InputOptionsState::handleJoystickInput(int base_x, std::string input[])
{
	auto& imgui = getIMGUI();

	imgui.doText(GEN_ID, Vector2(base_x + 34.0, 120.0), TextManager::OP_LEFT_BUTTON);
	if (imgui.doButton(GEN_ID, Vector2(base_x + 50, 150.0), input[IA_LEFT]))
	{
		mConfirmButtonReleased = false;
		mOldString = input[IA_LEFT];
		input[IA_LEFT] = "";
	}
	imgui.doText(GEN_ID, Vector2(base_x + 34.0, 190.0), TextManager::OP_RIGHT_BUTTON);
	if (imgui.doButton(GEN_ID, Vector2(base_x + 50, 220.0), input[IA_RIGHT]))
	{
		mConfirmButtonReleased = false;
		mOldString = input[IA_RIGHT];
		input[IA_RIGHT] = "";
	}
	imgui.doText(GEN_ID, Vector2(base_x + 34.0, 260.0), TextManager::OP_JUMP_BUTTON);
	if (imgui.doButton(GEN_ID, Vector2(base_x + 50, 290.0), input[IA_JUMP]))
	{
		mConfirmButtonReleased = false;
		mOldString = input[IA_JUMP];
		input[IA_JUMP] = "";
	}
}

void InputOptionsState::getInputPrompt(TextManager::STRING prompt, TextManager::STRING input)
{
	auto& imgui = getIMGUI();

	imgui.doOverlay(GEN_ID, Vector2(100.0, 150.0), Vector2(700.0, 450.0));
	imgui.doText(GEN_ID, Vector2(400.0, 250.0), prompt, TF_ALIGN_CENTER);
	imgui.doText(GEN_ID, Vector2(400.0, 300.0), input, TF_ALIGN_CENTER);
}

void InputOptionsState::getJoystickInput(std::string& action, TextManager::STRING input)
{
	// if already set, do nothing
	if (action != "")
		return;

	action = getInputMgr().getLastJoyAction();
	if(action == "") {
		mConfirmButtonReleased = true;
	}

	getInputPrompt(TextManager::OP_PRESS_BUTTON_FOR, input);
	if (!mConfirmButtonReleased) {
		action = "";
	}
	else if (getInputMgr().exit()) {
		action = mOldString;
	}

}

#else

void InputOptionsState::step_impl()
{
	IMGUI& imgui = getIMGUI();
	imgui.doCursor();
	imgui.doImage(GEN_ID, Vector2(400.0, 300.0), "background");
	imgui.doOverlay(GEN_ID, Vector2(0.0, 0.0), Vector2(800.0, 600.0));

	imgui.doText(GEN_ID, Vector2(43.0, 10.0), TextManager::OP_TOUCH_TYPE);
	if (imgui.doButton(GEN_ID, Vector2(70.0, 50.0), TextManager::OP_TOUCH_DIRECT))
		mBlobbyTouchType = 0;
	if (imgui.doButton(GEN_ID, Vector2(70.0, 100.0), TextManager::OP_TOUCH_ARROWS))
		mBlobbyTouchType = 1;
	if (mBlobbyTouchType == 0)
		imgui.doImage(GEN_ID, Vector2(52.0, 62.0), "gfx/pfeil_rechts.bmp");
	else
		imgui.doImage(GEN_ID, Vector2(52.0, 112.0), "gfx/pfeil_rechts.bmp");

	imgui.doOverlay(GEN_ID, Vector2(180.0, 150.0), Vector2(620.0, 490.0));
	imgui.doImage(GEN_ID, Vector2(400.0, 320.0), "background", Vector2(400.0, 300.0));

	// We draw the range of the touchsurfaces here
	if (mBlobbyTouchType == 0)
	{
		// Left arrowkey
		imgui.doOverlay(GEN_ID, Vector2(200.0 + 5.0, 170.0 + 100.0 + 5.0), Vector2(200.0 + 95.0 + 100.0, 170.0 + 295));
		imgui.doImage(GEN_ID, Vector2(289.0, 440.0), "gfx/pfeil_links.bmp");
		imgui.doImage(GEN_ID, Vector2(311.0, 440.0), "gfx/pfeil_rechts.bmp");
	}
	else
	{
		// Background is x: 200, y: 170, w: 400, h: 300

		// Left arrowkey
		imgui.doOverlay(GEN_ID, Vector2(200.0 + 5.0, 170.0 + 100.0 + 5.0), Vector2(200.0 + 95.0, 170.0 + 295));
		imgui.doImage(GEN_ID, Vector2(250.0, 440.0), "gfx/pfeil_links.bmp");

		// Right arrowkey
		imgui.doOverlay(GEN_ID, Vector2(200.0 + 5.0 + 100.0, 170.0 + 100.0 + 5.0), Vector2(200.0 + 95.0 + 100.0, 170.0 + 295));
		imgui.doImage(GEN_ID, Vector2(350.0, 440.0), "gfx/pfeil_rechts.bmp");
	}

	imgui.doOverlay(GEN_ID, Vector2(200.0 + 5.0 + 250.0, 170.0 + 100.0 + 5.0), Vector2(200.0 + 95.0 + 300.0, 170.0 + 295));
	imgui.doImage(GEN_ID, Vector2(525.0, 440.0), "gfx/pfeil_oben.bmp");


	if (imgui.doButton(GEN_ID, Vector2(224.0, 530.0), TextManager::LBL_OK))
	{
		save();
		switchState(new OptionState());
	}
	if (imgui.doButton(GEN_ID, Vector2(424.0, 530.0), TextManager::LBL_CANCEL))
	{
		switchState(new OptionState());
	}
}
#endif

const char* InputOptionsState::getStateName() const
{
	return "InputOptionsState";
}

void InputOptionsState::init()
{
	mSetKeyboard = 0;
	mOptionConfig.loadFile("inputconfig.xml");
	//left data:
#ifdef __SWITCH__
	mLeftDevice = "joystick";
#else
	mLeftDevice = mOptionConfig.getString("left_blobby_device");
#endif
	mLeftMouseJumpbutton = mOptionConfig.getInteger("left_blobby_mouse_jumpbutton");
	mLeftMouseSensitivity = mOptionConfig.getFloat("left_blobby_mouse_sensitivity");
	mLeftKeyboard[IA_LEFT] = mOptionConfig.getString("left_blobby_keyboard_left");
	mLeftKeyboard[IA_RIGHT] = mOptionConfig.getString("left_blobby_keyboard_right");
	mLeftKeyboard[IA_JUMP] = mOptionConfig.getString("left_blobby_keyboard_jump");
	mLeftJoystick[IA_LEFT] = mOptionConfig.getString("left_blobby_joystick_left");
	mLeftJoystick[IA_RIGHT] = mOptionConfig.getString("left_blobby_joystick_right");
	mLeftJoystick[IA_JUMP] = mOptionConfig.getString("left_blobby_joystick_jump");
	//right data:
#ifdef __SWITCH__
	mRightDevice = "joystick";
#else
	mRightDevice = mOptionConfig.getString("right_blobby_device");
#endif
	mRightMouseJumpbutton = mOptionConfig.getInteger("right_blobby_mouse_jumpbutton");
	mRightMouseSensitivity = mOptionConfig.getFloat("right_blobby_mouse_sensitivity");
	mRightKeyboard[IA_LEFT] = mOptionConfig.getString("right_blobby_keyboard_left");
	mRightKeyboard[IA_RIGHT] = mOptionConfig.getString("right_blobby_keyboard_right");
	mRightKeyboard[IA_JUMP] = mOptionConfig.getString("right_blobby_keyboard_jump");
	mRightJoystick[IA_LEFT] = mOptionConfig.getString("right_blobby_joystick_left");
	mRightJoystick[IA_RIGHT] = mOptionConfig.getString("right_blobby_joystick_right");
	mRightJoystick[IA_JUMP] = mOptionConfig.getString("right_blobby_joystick_jump");
	//global data:
	mBlobbyTouchType = mOptionConfig.getInteger("blobby_touch_type");
}

MiscOptionsState::MiscOptionsState() = default;
MiscOptionsState::~MiscOptionsState() = default;

void MiscOptionsState::save()
{
	mOptionConfig.setBool("showfps", mShowFPS);
	mOptionConfig.setBool("blood", mShowBlood);
	mOptionConfig.setFloat("global_volume", mVolume);
	mOptionConfig.setBool("mute", mMute);
	mOptionConfig.setInteger("gamefps", mGameFPS);
	mOptionConfig.setInteger("network_side", mNetworkSide);
	mOptionConfig.setString("language", mLanguage);
	mOptionConfig.setString("background", mBackgrounds[mBackground]);
	mOptionConfig.setString("rules", mRules[mRule] + ".lua");
	mOptionConfig.saveFile("config.xml");

	SpeedController::getMainInstance()->setDrawFPS(mOptionConfig.getBool("showfps"));
	getApp().getRenderManager().getBlood().enable(mOptionConfig.getBool("blood"));
	getApp().getSoundManager().setVolume(mOptionConfig.getFloat("global_volume"));
	getApp().getSoundManager().setMute(mOptionConfig.getBool("mute"));
	getApp().getRenderManager().setBackground(std::string("backgrounds/") + mOptionConfig.getString("background"));
	getIMGUI().setTextMgr(mOptionConfig.getString("language"));
}

void MiscOptionsState::step_impl()
{
	IMGUI& imgui = getIMGUI();
	imgui.doCursor();
	imgui.doImage(GEN_ID, Vector2(400.0, 300.0), "background");
	imgui.doOverlay(GEN_ID, Vector2(0.0, 0.0), Vector2(800.0, 600.0));

	imgui.doText(GEN_ID, Vector2(34.0, 10.0), TextManager::OP_BACKGROUND);
	unsigned tmp = mBackground;
#ifdef BLOBBY_MODERN_UI
    optionStepper(imgui, 34, 44, mBackgrounds, tmp);
#else
    imgui.doSelectbox(GEN_ID, Vector2(34.0, 40.0), Vector2(400.0, 175.0), mBackgrounds, tmp);
#endif

	if (tmp != mBackground)
	{
		mBackground = tmp;
		getApp().getRenderManager().setBackground(std::string("backgrounds/") + mBackgrounds[mBackground]);
	}
#ifdef BLOBBY_MODERN_UI
    imgui.doText(GEN_ID, Vector2(34, 145), TextManager::OP_RULES);
    optionStepper(imgui, 34, 179, mRules, mRule);
#else
    imgui.doText(GEN_ID, Vector2(34.0, 190.0), TextManager::OP_RULES);
    imgui.doSelectbox(GEN_ID, Vector2(34.0, 220.0), Vector2(400.0, 354.0), mRules, mRule);
#endif

	imgui.doText(GEN_ID, Vector2(484.0, 10.0), TextManager::OP_VOLUME);
	if (imgui.doScrollbar(GEN_ID, Vector2(484.0, 50.0), mVolume))
	{
		getApp().getSoundManager().setVolume(mVolume);
		playSound(SoundManager::IMPACT, 1.0);
	}
	if (imgui.doButton(GEN_ID, Vector2(531.0, 80.0), TextManager::OP_MUTE))
	{
		mMute = !mMute;
		getApp().getSoundManager().setMute(mMute);
		if (!mMute)
			playSound(SoundManager::IMPACT, 1.0);
	}
	if (mMute)
	{
		imgui.doImage(GEN_ID, Vector2(513.0, 92.0), "gfx/pfeil_rechts.bmp");
	}

#if BLOBBY_ON_DESKTOP
	if (imgui.doButton(GEN_ID, Vector2(484.0, 120.0), TextManager::OP_FPS))
	{
		mShowFPS = !mShowFPS;
		SpeedController::getMainInstance()->setDrawFPS(mShowFPS);
	}
	if (mShowFPS)
	{
		imgui.doImage(GEN_ID, Vector2(466.0, 132.0), "gfx/pfeil_rechts.bmp");
	}
#endif
	if (imgui.doButton(GEN_ID, Vector2(484.0, 160.0), TextManager::OP_BLOOD))
	{
		mShowBlood = !mShowBlood;
		getApp().getRenderManager().getBlood().enable(mShowBlood);
		getApp().getRenderManager().getBlood().spillBlood(Vector2(484.0, 160.0), 1.5, 2);
	}
	if (mShowBlood)
	{
		imgui.doImage(GEN_ID, Vector2(466.0 ,172.0), "gfx/pfeil_rechts.bmp");
	}

	imgui.doText(GEN_ID, Vector2(434.0, 200.0), TextManager::OP_NETWORK_SIDE);
	if (imgui.doButton(GEN_ID, Vector2(450.0, 240.0), TextManager::OP_LEFT))
		mNetworkSide = 0;
	if (imgui.doButton(GEN_ID, Vector2(630.0, 240.0), TextManager::OP_RIGHT))
		mNetworkSide = 1;
	if (mNetworkSide == 0)
		imgui.doImage(GEN_ID, Vector2(432.0, 252.0), "gfx/pfeil_rechts.bmp");
	else
		imgui.doImage(GEN_ID, Vector2(612.0, 252.0), "gfx/pfeil_rechts.bmp");

	imgui.doText(GEN_ID, Vector2(484.0, 290.0), TextManager::OP_SPEED);
	float gamefps = (mGameFPS - 30) / 90.0;
	if (gamefps < 0.0)
		gamefps = 0.0;
	imgui.doScrollbar(GEN_ID, Vector2(440.0, 330.0), gamefps);
		mGameFPS = (int)(gamefps*90.0+30);
	if (imgui.doButton(GEN_ID, Vector2(155.0, 380.0), TextManager::OP_VSLOW))
		mGameFPS = 30;
	if (imgui.doButton(GEN_ID, Vector2(450.0, 380.0), TextManager::OP_SLOW))
		mGameFPS = 60;
	if (imgui.doButton(GEN_ID, Vector2(319.0, 415.0), TextManager::OP_DEFAULT))
		mGameFPS = 75;
	if (imgui.doButton(GEN_ID, Vector2(155.0, 450.0), TextManager::OP_FAST))
		mGameFPS = 90;
	if (imgui.doButton(GEN_ID, Vector2(410.0, 450.0), TextManager::OP_VFAST))
		mGameFPS = 120;

	std::stringstream FPSInPercent;
	FPSInPercent << int((float)mGameFPS/75*100);
	FPSInPercent << "%";
	imgui.doText(GEN_ID, Vector2(660.0, 330.0), FPSInPercent.str());

	//! \todo this must be reworked
	auto olang = TextManager::languageNames().find(imgui.textMgr().getLang());
	if(++olang == TextManager::languageNames().end()){
		olang = TextManager::languageNames().begin();
	}
	if (imgui.doButton(GEN_ID, Vector2(300.0, 490.0), (*olang).second)){
		//! \todo autogenerierte liste mit allen lang_ dateien, namen auslesen
		mLanguage = (*olang).first;
		imgui.setTextMgr(mLanguage);
	}

	if (imgui.doButton(GEN_ID, Vector2(224.0, 530.0), TextManager::LBL_OK))
	{
		save();
		switchState(new OptionState());
	}
	if (imgui.doButton(GEN_ID, Vector2(424.0, 530.0), TextManager::LBL_CANCEL))
	{
		switchState(new OptionState());
	}
}

const char* MiscOptionsState::getStateName() const
{
	return "MiscOptionsState";
}

void MiscOptionsState::init()
{
	mOptionConfig.loadFile("config.xml");

	std::string currentBackground = mOptionConfig.getString("background");
	mBackground = -1;

	mBackgrounds = FileSystem::getSingleton().enumerateFiles("backgrounds", ".bmp", true);

	for(unsigned int i = 0; i < mBackgrounds.size(); ++i)
	{
		if (mBackgrounds[i] == currentBackground)
		{
			mBackground = i;
			break;
		}
	}

	std::string currentRules = mOptionConfig.getString("rules");
	currentRules = currentRules.substr(0, currentRules.length() - 4);
	mRule = -1;

	mRules = FileSystem::getSingleton().enumerateFiles("rules", ".lua", false);
    mRules.erase(std::remove(mRules.begin(), mRules.end(), "campaign"), mRules.end());

	for(unsigned int i = 0; i < mRules.size(); ++i)
	{
		if (mRules[i] == currentRules)
		{
			mRule = i;
			break;
		}
	}

	mShowFPS = mOptionConfig.getBool("showfps");
	mShowBlood = mOptionConfig.getBool("blood");
	mVolume = mOptionConfig.getFloat("global_volume");
	mMute = mOptionConfig.getBool("mute");
	mGameFPS = mOptionConfig.getInteger("gamefps");
	mNetworkSide = mOptionConfig.getInteger("network_side");
	mLanguage = mOptionConfig.getString("language");
}
