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
#include "LocalGameState.h"

/* includes */
#include "DuelMatch.h"
#include "InputManager.h"
#include "InputDevice.h"
#include "IMGUI.h"
#include "replays/ReplayRecorder.h"
#include "SoundManager.h"
#include "SpeedController.h"
#include "IUserConfigReader.h"
#include "UserConfig.h"
#include "Campaign.h"
#include "BlobbyApp.h"
#include "RenderManager.h"
#include "FileSystem.h"

#include "LocalInputSource.h"
#include "ScriptedInputSource.h"

/* implementation */
LocalGameState::~LocalGameState() = default;

void LocalGameState::leaveMatch()
{
    if (mCampaignStage < 0)
    {
        switchState(new MainMenuState());
        return;
    }

    UserConfig config;
    config.loadFile("config.xml");
    auto& renderer = getApp().getRenderManager();
    const std::string background = "backgrounds/" + config.getString("background", "strand2.bmp");
    if (!FileSystem::getSingleton().exists(background) || !renderer.setBackground(background))
        renderer.setBackground("backgrounds/strand2.bmp");
    const int wins = campaignWins();
    for (int side = 0; side < 2; ++side)
    {
        const auto identity = config.loadPlayerIdentity(static_cast<PlayerSide>(side), false);
        renderer.setBlobSkin(side, unlockedBlobSkin(config.getInteger(blobSkinSetting(side)), wins),
            identity.getStaticColor(), Color(static_cast<unsigned>(config.getInteger(blobBellySetting(side), 0xff9435))));
    }
    switchState(new CampaignState());
}

LocalGameState::LocalGameState(int players, int campaignStage, bool gradient)
    : mWinner(false), mLocalPlayers(players), mCampaignStage(campaignStage),
      mCampaignGradient(gradient), mRecorder(new ReplayRecorder())
{

}

std::shared_ptr<InputSource> LocalGameState::createInputSource( IUserConfigReader& config, PlayerSide side, const DuelMatch* match ) {
	std::string prefix = side == LEFT_PLAYER ? "left" : "right";
	try
	{
		// these operations may throw, i.e., when the script is not found (should not happen)
		//  or has errors
		if (config.getBool(prefix + "_player_human"))
		{
			return std::make_shared<LocalInputSource>(getInputMgr().beginGame(side));
		}
		else
		{
			return std::make_shared<ScriptedInputSource>("scripts/" + config.getString(prefix + "_script_name"),
														 side, config.getInteger(prefix + "_script_strength"), match);
		}
	} catch (std::exception& e)
	{
		/// \todo REWORK ERROR REPORTING
		std::cerr << e.what() << std::endl;
		return std::make_shared<InputSource>();
	}
}

void LocalGameState::init()
{
    auto config = std::make_shared<UserConfig>();
    config->loadFile("config.xml");
    if(mLocalPlayers>0) {
        config->setBool("left_player_human",true);
        config->setBool("right_player_human",mLocalPlayers==2);
    }
    if (mCampaignStage >= 0)
    {
        config->setString("right_script_name", "balanced.lua");
        config->setInteger("right_script_strength", campaignRoster[mCampaignStage].weakness);
    }
    mHuman[0]=config->getBool("left_player_human");
    mHuman[1]=config->getBool("right_player_human");
	PlayerIdentity leftPlayer = config->loadPlayerIdentity(LEFT_PLAYER, false);
	PlayerIdentity rightPlayer = config->loadPlayerIdentity(RIGHT_PLAYER, false);

    if (mCampaignStage >= 0)
    {
        const auto& opponent = campaignRoster[mCampaignStage];
        leftPlayer.setName(config->getString(campaignNameSetting, leftPlayer.getName()));
        rightPlayer.setName(opponent.name);
        rightPlayer.setOscillating(false);
        auto& renderer = getApp().getRenderManager();
        if (!FileSystem::getSingleton().exists(opponent.background) || !renderer.setBackground(opponent.background))
            renderer.setBackground("backgrounds/strand2.bmp");
        renderer.setBlobSkin(LEFT_PLAYER, mCampaignGradient ? BlobSkin::Gradient : BlobSkin::Classic,
            leftPlayer.getStaticColor(), Color(static_cast<unsigned>(config->getInteger(blobBellySetting(0), 0xff9435))));
        renderer.setBlobSkin(RIGHT_PLAYER, opponent.skin, rightPlayer.getStaticColor(), Color());
    }

	// create default replay name
	setDefaultReplayName(leftPlayer.getName(), rightPlayer.getName());

	// set speed
	SpeedController::getMainInstance()->setGameSpeed( (float)config->getInteger("gamefps") );

	playSound(SoundManager::WHISTLE, ROUND_START_SOUND_VOLUME);

	const std::string rules = mCampaignStage >= 0 ? campaignRules : config->getString("rules");
	mMatch.reset(new DuelMatch(false, rules));
	std::shared_ptr<InputSource> leftInput = createInputSource(*config, LEFT_PLAYER, mMatch.get());
	std::shared_ptr<InputSource> rightInput = createInputSource(*config, RIGHT_PLAYER, mMatch.get());
	mMatch->setPlayers(leftPlayer, rightPlayer);
	mMatch->setInputSources(leftInput, rightInput);

	mRecorder->setPlayerNames(leftPlayer.getName(), rightPlayer.getName());
	mRecorder->setPlayerColors( leftPlayer.getStaticColor(), rightPlayer.getStaticColor() );
	mRecorder->setGameSpeed((float)config->getInteger("gamefps"));
	mRecorder->setGameRules(rules);
}



void LocalGameState::step_impl()
{
	IMGUI& imgui = getIMGUI();
#ifdef BLOBBY_SWITCH2
    auto& controllers=getInputMgr().controllers();
    const bool disconnected=mLocalPlayers>0 && !controllers.ready(mLocalPlayers);
    if(disconnected && !mWinner) mMatch->pause();
    if(mMatch->isPaused() || mWinner) controllers.stopAll();
#endif

	if(!mErrorMessage.empty())
	{
		displayErrorMessageBox();
	}
	else if (mSaveReplay)
	{
		if ( displaySaveReplayPrompt() )
		{
			saveReplay( *mRecorder );
		}
	}
	else if (mMatch->isPaused() && !mWinner)
	{
		displayQueryPrompt(200,
			TextManager::LBL_CONF_QUIT,
			std::make_tuple(TextManager::LBL_YES, [&](){ leaveMatch(); }),
            std::make_tuple(TextManager::LBL_NO, [&](){
#ifdef BLOBBY_SWITCH2
                if(disconnected) return;
                controllers.blockHeldJump(LEFT_PLAYER);

                controllers.blockHeldJump(RIGHT_PLAYER);

#endif
                mMatch->unpause(); }),
			std::make_tuple(TextManager::RP_SAVE, [&](){ mSaveReplay = true; imgui.resetSelection(); }));

		imgui.doCursor();
#ifdef BLOBBY_SWITCH2
        if(disconnected) imgui.doText(GEN_ID,Vector2(400,450),"RECONNECT THE MISSING CONTROLLER",TF_SMALL_FONT|TF_ALIGN_CENTER);
#endif
	}
	else if (mWinner)
	{
		displayWinningPlayerScreen( mMatch->winningPlayer() );
        if (mCampaignStage >= 0)
        {
            const bool won = mMatch->winningPlayer() == LEFT_PLAYER;
            const int next = mCampaignStage + 1;
            if (won && !mCampaignSaved)
            {
                imgui.doText(GEN_ID, Vector2(400,310), "SAVE FAILED", TF_SMALL_FONT | TF_ALIGN_CENTER);
                if (imgui.doButton(GEN_ID, Vector2(400,350), "RETRY SAVE", TF_ALIGN_CENTER))
                    mCampaignSaved = saveCampaignStage(next);
            }
            else
            {
                if (won)
                    imgui.doText(GEN_ID, Vector2(400,310), std::string("SKIN UNLOCKED: ") +
                        campaignRoster[mCampaignStage].name, TF_SMALL_FONT | TF_ALIGN_CENTER);
                const char* action = won ? (next == campaignLength ? "FINISH" : "NEXT OPPONENT") : "RETRY OPPONENT";
                if (imgui.doButton(GEN_ID, Vector2(400,350), action, TF_ALIGN_CENTER))
                {
                    if (won && next == campaignLength) leaveMatch();
                    else switchState(new LocalGameState(1, won ? next : mCampaignStage, mCampaignGradient));
                }
            }
            if (imgui.doButton(GEN_ID, Vector2(400,410), "BACK TO CAMPAIGN", TF_ALIGN_CENTER))
                leaveMatch();
        }
        else
        {
			if (imgui.doButton(GEN_ID, Vector2(310, 340), TextManager::LBL_OK))
			{
				switchState(new MainMenuState());
			}
			if (imgui.doButton(GEN_ID, Vector2(420, 340), TextManager::GAME_TRY_AGAIN))
			{
				switchState(new LocalGameState(mLocalPlayers));
			}
			if (imgui.doButton(GEN_ID, Vector2(500, 390), TextManager::RP_SAVE, TF_ALIGN_CENTER))
			{
				mSaveReplay = true;
				imgui.resetSelection();
			}
        }
	}
	else if (is_exiting())
	{
		if (mSaveReplay)
		{
			mSaveReplay = false;
			getIMGUI().resetSelection();
		}
		else if (mMatch->isPaused())
		{
			switchState(new MainMenuState);
		}
		else
		{
			mMatch->pause();
		}
	}
	else
	{
		mRecorder->record(mMatch->getState());
		mMatch->step();
#ifdef BLOBBY_SWITCH2
        for(const auto& event:mMatch->getEvents())
            if(event.event==MatchEvent::BALL_HIT_BLOB && event.side>=LEFT_PLAYER && event.side<=RIGHT_PLAYER && mHuman[event.side])
                controllers.hit(event.side);
#endif

		if (mMatch->winningPlayer() != NO_PLAYER)
		{
			mWinner = true;
            if (mCampaignStage >= 0 && mMatch->winningPlayer() == LEFT_PLAYER)
                mCampaignSaved = saveCampaignStage(mCampaignStage + 1);
			mRecorder->record(mMatch->getState());
			mRecorder->finalize( mMatch->getScore(LEFT_PLAYER), mMatch->getScore(RIGHT_PLAYER) );
		}

		presentGame();
	}

	presentGameUI();
}

const char* LocalGameState::getStateName() const
{
	return "LocalGameState";
}
