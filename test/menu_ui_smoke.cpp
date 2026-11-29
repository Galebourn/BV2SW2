#include <SDL.h>
#include <algorithm>
#include <cassert>
#include <memory>
#include <string>
#include "BlobbyApp.h"
#include "state/Campaign.h"
#include "SoundManager.h"
#include "state/OptionsState.h"
#include "FileSystem.h"
#include "FileWrite.h"
#include "UserConfig.h"
#include "SpeedController.h"
#include "IMGUI.h"
#include "state/State.h"
#include "state/LocalGameState.h"
#include "DisplayLayout.h"
#include "DuelMatch.h"
#include "GameLogic.h"

#include "ScriptedInputSource.h"

#include <cstdio>


static void key(SDL_Keycode code, bool repeat = false)
{
    SDL_Event event{};
    event.type = SDL_KEYDOWN;
    event.key.repeat = repeat;
    event.key.keysym.sym = code;
    SDL_PushEvent(&event);
}
static void touch(Uint32 type, float x, float y)
{
    SDL_Event event{};
    event.type = type;
    event.tfinger.fingerId = 42;
    event.tfinger.x = x / 800.0f;
    event.tfinger.y = y / 600.0f;
    SDL_PushEvent(&event);
}
static void shot(BlobbyApp& app, const char* path)
{
    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0,800,600,32,SDL_PIXELFORMAT_ARGB8888);
    assert(surface);
    assert(SDL_RenderReadPixels(SDL_GetRenderer(app.getWindow()),nullptr,surface->format->format,surface->pixels,surface->pitch)==0);
    assert(SDL_SaveBMP(surface,path)==0);
    SDL_FreeSurface(surface);
}
static void checkProfileSprites(BlobbyApp& app)
{
    SDL_Surface* bmp = SDL_LoadBMP("data/gfx/royal-profiles.bmp");
    assert(bmp && bmp->w == 375 && bmp->h == 1785);
    SDL_Surface* atlas = SDL_ConvertSurfaceFormat(bmp, SDL_PIXELFORMAT_ABGR8888, 0);
    SDL_FreeSurface(bmp);
    assert(atlas);

    auto& renderer = app.getRenderManager();
    auto* sdl = SDL_GetRenderer(app.getWindow());
    const BlobSkin skins[] = {BlobSkin::RoseGala, BlobSkin::SunGala, BlobSkin::StarGala, BlobSkin::Yoshi, BlobSkin::Kirby,
        BlobSkin::CaptainSyrup, BlobSkin::Ashley, BlobSkin::ScarletStage, BlobSkin::JungleTie,
        BlobSkin::EmberShell, BlobSkin::Samus, BlobSkin::Link, BlobSkin::Ganondorf,
        BlobSkin::RedCap, BlobSkin::GreenCap, BlobSkin::GoldCap, BlobSkin::VioletCap};
    for (int row = 0; row < static_cast<int>(sizeof(skins) / sizeof(skins[0])); ++row)
    {
        renderer.drawOverlay(1, Vector2(0,0), Vector2(800,600), Color(13,19,28));
        renderer.drawBlob(Vector2(200,300), Color(), skins[row]);
        renderer.drawBlob(Vector2(600,300), Color(), skins[row]);
        SDL_Color left[75 * 105]{}, right[75 * 105]{};
        const SDL_Rect leftRect{163,240,75,105}, rightRect{563,240,75,105};
        assert(SDL_RenderReadPixels(sdl, &leftRect, SDL_PIXELFORMAT_ABGR8888, left, 75*sizeof(SDL_Color))==0);
        assert(SDL_RenderReadPixels(sdl, &rightRect, SDL_PIXELFORMAT_ABGR8888, right, 75*sizeof(SDL_Color))==0);
        const auto* source = reinterpret_cast<const SDL_Color*>(
            static_cast<const Uint8*>(atlas->pixels) + (row*105 + 48)*atlas->pitch);
        const SDL_Color match = source[38];
        const SDL_Color rendered = left[48*75+38];
        assert(match.a == 255 && match.r == rendered.r && match.g == rendered.g && match.b == rendered.b);
        // The aura advances on its own clock between draws.
        if (skins[row] == BlobSkin::Ganondorf) continue;
        for (int y = 0; y < 105; ++y)
            for (int x = 0; x < 75; ++x)
            {
                const auto a = left[y*75+x], b = right[y*75+74-x];
                assert(a.r==b.r && a.g==b.g && a.b==b.b);
            }
    }
    SDL_FreeSurface(atlas);
    renderer.refresh();
}

static void benchmarkDifficulty()
{
    for (auto weakSide : {LEFT_PLAYER, RIGHT_PLAYER})
    {
        DuelMatch match(false, "default.lua");
        match.setPlayers(PlayerIdentity{}, PlayerIdentity{});
        auto left = std::make_shared<ScriptedInputSource>("scripts/reduced", LEFT_PLAYER,
                                                         weakSide == LEFT_PLAYER ? 25 : 0, &match);
        auto right = std::make_shared<ScriptedInputSource>("scripts/reduced", RIGHT_PLAYER,
                                                          weakSide == RIGHT_PLAYER ? 25 : 0, &match);
        left->setWaitTime(0);
        right->setWaitTime(0);
        match.setInputSources(left, right);
        for (int frame = 0; frame < 9000 && match.winningPlayer() == NO_PLAYER; ++frame)
            match.step();
        const auto strongSide = weakSide == LEFT_PLAYER ? RIGHT_PLAYER : LEFT_PLAYER;
        std::printf("Default bot 9000-frame benchmark, Weak side %d: Strong %d, Weak %d.\n",
                    int(weakSide), match.getScore(strongSide), match.getScore(weakSide));
    }
}
static void benchmarkBalanced()
{
    const auto scripts = FileSystem::getSingleton().enumerateFiles("scripts", ".lua");
    assert(std::find(scripts.begin(), scripts.end(), "balanced") != scripts.end());
    for (auto botSide : {LEFT_PLAYER, RIGHT_PLAYER})
    {
        for (int delay : {0, 13, 25})
        {
            DuelMatch match(false, "default.lua");
            match.setPlayers(PlayerIdentity{}, PlayerIdentity{});
            match.resetBall(botSide);
            auto left = std::make_shared<ScriptedInputSource>(
                botSide == LEFT_PLAYER ? "scripts/balanced" : "scripts/reduced",
                LEFT_PLAYER, botSide == LEFT_PLAYER ? delay : 13, &match);
            auto right = std::make_shared<ScriptedInputSource>(
                botSide == RIGHT_PLAYER ? "scripts/balanced" : "scripts/reduced",
                RIGHT_PLAYER, botSide == RIGHT_PLAYER ? delay : 13, &match);
            left->setWaitTime(0);
            right->setWaitTime(0);
            match.setInputSources(left, right);
            bool rallyStarted = false;
            for (int frame = 0; frame < 9000 && match.winningPlayer() == NO_PLAYER; ++frame)
            {
                match.step();
                rallyStarted = rallyStarted || match.getBallActive();
            }
            assert(rallyStarted);
            const auto otherSide = botSide == LEFT_PLAYER ? RIGHT_PLAYER : LEFT_PLAYER;
            std::printf("Balanced vs Reduced, side %d delay %d: %d-%d.\n", int(botSide), delay,
                        match.getScore(botSide), match.getScore(otherSide));
        }
    }
}

static void checkWeakBot()

{

    for (auto side : {LEFT_PLAYER, RIGHT_PLAYER})

    {

        DuelMatch match(false, "default.lua");

        match.setPlayers(PlayerIdentity{}, PlayerIdentity{});

        auto weak = std::make_shared<ScriptedInputSource>("scripts/reduced", side, 25, &match);

        auto strong = std::make_shared<ScriptedInputSource>("scripts/reduced", side, 0, &match);

        match.setInputSources(weak, strong);

        auto state = match.getState();

        state.logicState.isGameRunning = true;

        state.logicState.isBallValid = true;

        state.worldState.ballPosition = Vector2(side == LEFT_PLAYER ? 396 : 404, 345);

        state.worldState.ballVelocity = Vector2(side == LEFT_PLAYER ? -8 : 8, 4);

        match.setState(state);

        const auto quick = strong->getNextInput().toPlayerInput(&match);

        assert(quick.left || quick.right || quick.up);

        for (int frame = 0; frame < 43; ++frame)

        {

            const auto slow = weak->getNextInput().toPlayerInput(&match);

            assert(!slow.left && !slow.right && !slow.up);

        }

        const auto reacted = weak->getNextInput().toPlayerInput(&match);

        assert(reacted.left || reacted.right || reacted.up);

        std::printf("Default bot incoming return, side %d: Strong immediate; Weak after 43 frames.\n", int(side));

    }

}



int main(int argc, char** argv)
{
    (void)argc;
    SDL_SetHint(SDL_HINT_RENDER_DRIVER,"software");
    assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_JOYSTICK)==0);
    FileSystem fs(argv[0]);
    fs.setWriteDir("/tmp/bv2-menu-test");
    fs.addToSearchPath("data");
    checkWeakBot();

    benchmarkDifficulty();
    for (auto scorer : {LEFT_PLAYER, RIGHT_PLAYER})
    {
        auto rules = createGameLogic(campaignRules, 15);
        assert(rules->getScoreToWin() == 5);
        rules->setScore(LEFT_PLAYER, 4);
        rules->setScore(RIGHT_PLAYER, 4);
        rules->onServe();
        rules->onBallHitsGround(scorer == LEFT_PLAYER ? RIGHT_PLAYER : LEFT_PLAYER);
        assert(rules->getScore(scorer) == 5);
        assert(rules->getWinningPlayer() == NO_PLAYER);

        auto extended = createGameLogic(campaignRules, 15);
        extended->setScore(scorer, 5);
        extended->setScore(scorer == LEFT_PLAYER ? RIGHT_PLAYER : LEFT_PLAYER, 4);
        extended->onServe();
        extended->onBallHitsGround(scorer == LEFT_PLAYER ? RIGHT_PLAYER : LEFT_PLAYER);
        assert(extended->getScore(scorer) == 6);
        assert(extended->getWinningPlayer() == scorer);

        auto belowTarget = createGameLogic(campaignRules, 15);
        belowTarget->setScore(scorer, 3);
        belowTarget->onServe();
        belowTarget->onBallHitsGround(scorer == LEFT_PLAYER ? RIGHT_PLAYER : LEFT_PLAYER);
        assert(belowTarget->getScore(scorer) == 4);
        assert(belowTarget->getWinningPlayer() == NO_PLAYER);
    }
    benchmarkBalanced();

    UserConfig config;
    config.loadFile("config.xml");
    SpeedController speed(75);
    SpeedController::setMainInstance(&speed);
    BlobbyApp app(std::unique_ptr<State>(new MainMenuState()),config);
    auto& gui=app.getIMGUI();
    auto& renderer=app.getRenderManager();
    checkProfileSprites(app);
    renderer.refresh();
    bool yes=false,no=false;
    auto dialog=[&]() {
        app.getInputManager().updateInput(); gui.begin();
        gui.doOverlay(1,Vector2(0,0),Vector2(800,600));
        gui.doText(2,Vector2(400,200),"DO YOU WANT TO QUIT?",TF_ALIGN_CENTER);
        yes=gui.doButton(10,Vector2(280,300),"YES");
        no=gui.doButton(20,Vector2(440,300),"NO");
        gui.end(renderer); renderer.refresh();
    };
    dialog(); key(SDLK_RIGHT); dialog(); key(SDLK_RETURN); dialog();
    assert(no && !yes);
    key(SDLK_LEFT); dialog(); key(SDLK_RETURN); dialog();
    assert(yes && !no);
    shot(app,"/tmp/bv2-menu-test/dialog.bmp");

    gui.resetSelection();
    unsigned selected=0; float volume=0.5f; bool saved=false;
    const std::vector<std::string> entries{"HUMAN","EASY BOT","MEDIUM BOT","HARD BOT"};
    auto options=[&]() {
        app.getInputManager().updateInput(); gui.begin();
        gui.doOverlay(1,Vector2(0,0),Vector2(800,600));
        gui.doText(2,Vector2(40,25),"PLAYER");
        gui.doText(3,Vector2(430,25),"VOLUME");
        gui.doSelectbox(10,Vector2(40,70),Vector2(360,260),entries,selected);
        gui.doScrollbar(20,Vector2(430,70),volume);
        saved=gui.doButton(30,Vector2(430,210),"SAVE");
        gui.end(renderer); renderer.refresh();
    };
    options(); key(SDLK_RETURN); options(); key(SDLK_DOWN); options();
    assert(selected==1);
    key(SDLK_ESCAPE); options(); key(SDLK_RIGHT); options();
    assert(selected==1); // Right changes focus, not a list's vertical value.
    key(SDLK_RETURN); options(); key(SDLK_RIGHT); options();
    assert(volume>0.59f && volume<0.61f);
    key(SDLK_ESCAPE); options(); key(SDLK_DOWN); options();
    key(SDLK_RETURN); options(); assert(saved);
    shot(app,"/tmp/bv2-menu-test/options.bmp");
    touch(SDL_FINGERDOWN,460,220); options(); assert(saved);
    touch(SDL_FINGERUP,460,220); options();
    touch(SDL_FINGERDOWN,80,145); options(); assert(selected==2);
    touch(SDL_FINGERUP,80,145); options();
    touch(SDL_FINGERDOWN,530,80); options();
    touch(SDL_FINGERMOTION,610,80); options();
    assert(volume>0.89f && volume<0.91f);
    touch(SDL_FINGERUP,610,80); options();
    touch(SDL_FINGERDOWN,760,500); options();
    assert(volume>0.89f && volume<0.91f); // Released slider no longer follows touch.
    touch(SDL_FINGERUP,760,500); options();
    shot(app,"/tmp/bv2-menu-test/touch.bmp");
    // Back must choose Cancel, not a No toggle elsewhere on an options page.
    gui.resetSelection();
    bool toggled=false,cancelled=false;
    auto backMenu=[&]() {
        app.getInputManager().updateInput(); gui.begin();
        toggled=gui.doButton(10,Vector2(40,100),TextManager::LBL_NO);
        cancelled=gui.doButton(20,Vector2(440,500),TextManager::LBL_CANCEL);
        gui.end(renderer); renderer.refresh();
    };
    backMenu(); key(SDLK_ESCAPE); backMenu(); assert(cancelled && !toggled);

    // Render the actual shipped screens with the same renderer and font.
    auto screen=[&]() {
        app.getInputManager().updateInput(); gui.begin(); app.step();
        gui.end(renderer); renderer.refresh();
    };
    app.switchToState(std::unique_ptr<State>(new MainMenuState()));
    screen(); screen(); shot(app,"/tmp/bv2-menu-test/main-menu.bmp");
    key(SDLK_RIGHT); screen(); key(SDLK_RETURN); screen();
    assert(std::string(app.getCurrenStateName())=="ControllerSetupState");
    screen(); shot(app,"/tmp/bv2-menu-test/two-players.bmp");
    // Toggle rumble by touch, then check persistence instead of only drawing it.
    touch(SDL_FINGERDOWN,80,380); screen();
    touch(SDL_FINGERUP,80,380); screen();
    UserConfig savedConfig; savedConfig.loadFile("config.xml");
    assert(!savedConfig.getBool("rumble",true));
    touch(SDL_FINGERDOWN,80,380); screen();
    touch(SDL_FINGERUP,80,380); screen();
    UserConfig savedEnabled; savedEnabled.loadFile("config.xml");
    assert(savedEnabled.getBool("rumble",false));
    key(SDLK_ESCAPE); screen();
    assert(std::string(app.getCurrenStateName())=="MainMenuState");
    screen(); key(SDLK_DOWN); screen();
    key(SDLK_DOWN, true); screen(); // Holding Down cannot skip Campaign.
    key(SDLK_RETURN); screen();
    assert(std::string(app.getCurrenStateName())=="CampaignState");
    screen();
    touch(SDL_FINGERDOWN,465,372); screen();
    touch(SDL_FINGERUP,465,372); screen();
    SDL_Event text{};
    text.type = SDL_TEXTINPUT;
    text.text.text[0] = 'X';
    SDL_PushEvent(&text);
    screen();
    touch(SDL_FINGERDOWN,400,525); screen();
    touch(SDL_FINGERUP,400,525); screen();
    UserConfig namedCampaign;
    namedCampaign.loadFile("config.xml");
    assert(!namedCampaign.getString(campaignNameSetting).empty());
    assert(namedCampaign.getString(campaignNameSetting).back() == 'X');
    assert(std::string(app.getCurrenStateName())=="MainMenuState");
    screen();
    touch(SDL_FINGERDOWN,480,357); screen();
    touch(SDL_FINGERUP,480,357); screen();
    assert(std::string(app.getCurrenStateName())=="OptionState");
    app.switchToState(std::unique_ptr<State>(new MainMenuState()));
    screen(); screen(); key(SDLK_RETURN); screen();
    assert(std::string(app.getCurrenStateName())=="ControllerSetupState");
    screen(); shot(app,"/tmp/bv2-menu-test/single-player.bmp");
    app.switchToState(std::unique_ptr<State>(new OptionState()));
    screen(); screen(); shot(app,"/tmp/bv2-menu-test/player-options.bmp");
    app.switchToState(std::unique_ptr<State>(new GraphicOptionsState()));
    screen(); screen(); shot(app,"/tmp/bv2-menu-test/graphics-options.bmp");
    app.switchToState(std::unique_ptr<State>(new LocalGameState(2)));
    screen(); screen();
    assert(std::string(app.getCurrenStateName())=="LocalGameState");
    for(const std::string name:{"lagoon","sunset","moonlight","jungle-island"}) {
        assert(renderer.setBackground("backgrounds/"+name+".bmp"));
        screen();
        const std::string path="/tmp/bv2-menu-test/field-"+name+".bmp";
        shot(app,path.c_str());
    }

    // Presentation modes at a real 1920x1080 output, with the same game world.
    SDL_SetWindowSize(app.getWindow(),1920,1080);
    auto* sdl=SDL_GetRenderer(app.getWindow());
    auto outputShot=[&](const char* path) {
        SDL_Texture* target=SDL_GetRenderTarget(sdl);
        SDL_SetRenderTarget(sdl,nullptr);
        SDL_Surface* pixels=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_ARGB8888);
        assert(pixels && SDL_RenderReadPixels(sdl,nullptr,pixels->format->format,pixels->pixels,pixels->pitch)==0);
        assert(SDL_SaveBMP(pixels,path)==0);
        SDL_FreeSurface(pixels); SDL_SetRenderTarget(sdl,target);
    };
    for(int mode=0;mode<3;++mode) {
        renderer.setDisplayMode(mode); screen();
        const std::string path="/tmp/bv2-menu-test/display-mode-"+std::to_string(mode)+".bmp";
        outputShot(path.c_str());
        auto centre=renderer.normalizedToGame(0.5f,0.5f);
        assert(std::abs(centre.x-400)<0.01f && std::abs(centre.y-300)<0.01f);
        auto edge=renderer.normalizedToGame(0.05f,0.5f);
        assert(mode==0 ? edge.x>0 : edge.x<0);
    }
    renderer.setDisplayMode(0);
    app.switchToState(std::unique_ptr<State>(new GraphicOptionsState())); screen(); screen();
    auto tapGame=[&](float x,float y) {
        float nx=x/800.0f;
        if(renderer.getDisplayMode()!=0) nx=(240+x*1.8f)/1920;
        touch(SDL_FINGERDOWN,nx*800,y); screen();
        touch(SDL_FINGERUP,nx*800,y); screen();
    };
    tapGame(480,44); assert(renderer.getDisplayMode()==1);
    tapGame(480,44); assert(renderer.getDisplayMode()==2);
    // Touching the decorative region must not be clamped into an edge button.
    touch(SDL_FINGERDOWN,20,44); screen(); touch(SDL_FINGERUP,20,44); screen();
    assert(renderer.getDisplayMode()==2);
    tapGame(450,540); assert(renderer.getDisplayMode()==0); // Cancel restores.
    app.switchToState(std::unique_ptr<State>(new GraphicOptionsState())); screen(); screen();
    tapGame(480,44); assert(renderer.getDisplayMode()==1);
    assert(savedBlobSkin(2) == BlobSkin::Classic);
    assert(isSkinUnlocked(BlobSkin::Classic, 0) && isSkinUnlocked(BlobSkin::Gradient, 0));
    assert(!isSkinUnlocked(BlobSkin::RedCap, 0));
    assert(unlockedBlobSkin(static_cast<int>(BlobSkin::RedCap), 0) == BlobSkin::Classic);
    assert(isSkinUnlocked(BlobSkin::RedCap, 1) && !isSkinUnlocked(BlobSkin::GreenCap, 1));
    assert(isSkinUnlocked(BlobSkin::Ganondorf, campaignLength));

    // Verify the empty picker skips every opponent and selects Gradient.
    tapGame(242,168);
    tapGame(250,540);
    UserConfig freshOptions;
    freshOptions.loadFile("config.xml");
    assert(freshOptions.getInteger("left_blobby_skin",-1)==static_cast<int>(BlobSkin::Gradient));

    // Recover an older build's failed Luigi save, then simulate a torn slot write.
    {
        FileWrite checkpoint("campaign.save");
        checkpoint.writeByte(1);
        checkpoint.writeByte(1);
        checkpoint.close();
        FileWrite pending("campaign.save.tmp");
        pending.writeByte(1);
        pending.writeByte(2);
        pending.close();
    }
    assert(campaignWins() == 2);
    assert(saveCampaignStage(3) && saveCampaignStage(4));
    {
        FileWrite torn("campaign.save.b");
        torn.writeByte(2);
        torn.close();
    }
    assert(campaignWins() == 3);
    assert(saveCampaignStage(4) && campaignWins() == 4);

    // A returning player with a completed campaign can browse every costume.
    assert(saveCampaignStage(campaignLength));
    freshOptions.setInteger("left_blobby_skin",static_cast<int>(BlobSkin::Classic));
    freshOptions.saveFile("config.xml");
    app.switchToState(std::unique_ptr<State>(new GraphicOptionsState())); screen(); screen();

    tapGame(242,168); // Previous from Classic wraps to Ganondorf.
    tapGame(242,168); // Ashley.
    tapGame(242,168); // Captain Syrup.
    tapGame(242,168); // Kirby.
    tapGame(242,168); // Yoshi.
    tapGame(242,168); // Samus.

    tapGame(242,168); // Link.

    tapGame(242,168); // Gradient.

    tapGame(72,215);  // Separate top color screen.

    tapGame(305,245); // Yellow region of the hue ring.

    tapGame(267,247); // Near full saturation and brightness.

    outputShot("/tmp/bv2-menu-test/color-wheel.bmp");

    tapGame(474,516); // Done.

    tapGame(280,215); // Separate belly color screen.

    tapGame(565,231); // Red channel halfway.

    tapGame(581,255); // Green near 148.

    tapGame(665,282); // Full blue.

    tapGame(474,516); // Done.

    tapGame(85,265);  // Outline on for Player 1.

    tapGame(502,168); // Right skin: Mario.

    tapGame(502,168); // Right skin: Luigi, skipping retired Trail Crew.

    tapGame(250,540);
    UserConfig displaySaved; displaySaved.loadFile("config.xml");
    assert(displaySaved.getInteger("display_mode",-1)==1);
    assert(displaySaved.getInteger("left_blobby_color_r",-1)>220);

    assert(displaySaved.getInteger("left_blobby_color_g",-1)>215);

    assert(displaySaved.getInteger("left_blobby_color_b",-1)<30);

    assert(displaySaved.getInteger("left_blobby_skin",-1)==static_cast<int>(BlobSkin::Gradient));
    const Color savedBelly(static_cast<unsigned>(displaySaved.getInteger("left_blobby_belly",-1)));
    assert(savedBelly.r >= 125 && savedBelly.r <= 130);
    assert(savedBelly.g >= 146 && savedBelly.g <= 150 && savedBelly.b >= 253);

    assert(displaySaved.getBool("left_blobby_outline"));

    assert(!displaySaved.getBool("right_blobby_outline"));

    assert(displaySaved.getInteger("right_blobby_skin",-1)==static_cast<int>(BlobSkin::GreenCap));

    app.switchToState(std::unique_ptr<State>(new GraphicOptionsState())); screen(); screen();
    assert(renderer.getDisplayMode()==1);
    outputShot("/tmp/bv2-menu-test/display-options.bmp");
    return 0;
}

