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
#include "RenderManagerSDL.h"
#include "DisplayLayout.h"
#include "ColorWheel.h"

/* includes */
#include "FileExceptions.h"
#include "FileSystem.h"
#include "DuelMatchState.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

/* implementation */
SDL_Surface* RenderManagerSDL::colorSurface(SDL_Surface *surface, Color color)
{
	// Create new surface
	SDL_Surface *newSurface = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_ABGR8888, 0);

	SDL_LockSurface(newSurface);

	Uint32* surface_pixels = (Uint32*)newSurface->pixels;

	for (int p = 0; p < newSurface->w * newSurface->h; ++p)
	{
		SDL_Color pixel;
		SDL_GetRGBA(surface_pixels[p], newSurface->format, &pixel.r, &pixel.g, &pixel.b, &pixel.a);

		const bool color_key = !(pixel.r | pixel.g | pixel.b);

		if(!color_key)
		{
			int rr = (int(pixel.r) * int(color.r)) >> 8;
			int rg = (int(pixel.g) * int(color.g)) >> 8;
			int rb = (int(pixel.b) * int(color.b)) >> 8;
			int fak = int(pixel.r) * 5 - 4 * 256 - 138;

			auto clamp = [fak](int value) {
				// Bright pixels in the original image should remain bright!
				if (fak > 0)
					value += fak;
				// This is clamped to 1 because dark colors may would be
				// color-keyed otherwise
				return std::max(1, std::min(value, 255));
			};

			surface_pixels[p] = SDL_MapRGBA(newSurface->format, clamp(rr), clamp(rg), clamp(rb), pixel.a);
		}


	}
	SDL_UnlockSurface(newSurface);

	// Use a black color-key
	SDL_SetColorKey(newSurface, SDL_TRUE, SDL_MapRGB(newSurface->format, 0, 0, 0));

	return newSurface;
}

RenderManagerSDL::RenderManagerSDL() = default;

std::unique_ptr<RenderManager> RenderManager::createRenderManagerSDL()
{
	return std::unique_ptr<RenderManager>{new RenderManagerSDL()};
}

namespace
{
constexpr int capHeight = 16;
constexpr int profileWidth = 75;
constexpr int profileHeight = 89 + capHeight;
constexpr int profileFrameCount = 5;
constexpr int royalProfileCount = 3;
constexpr int profileSpriteCount = 17;

int profileSpriteRow(BlobSkin skin)
{
    switch (skin)
    {
        case BlobSkin::RoseGala: return 0;
        case BlobSkin::SunGala: return 1;
        case BlobSkin::StarGala: return 2;
        case BlobSkin::Yoshi: return 3;
        case BlobSkin::Kirby: return 4;
        case BlobSkin::CaptainSyrup: return 5;
        case BlobSkin::Ashley: return 6;
        case BlobSkin::ScarletStage: return 7;
        case BlobSkin::JungleTie: return 8;
        case BlobSkin::EmberShell: return 9;
        case BlobSkin::Samus: return 10;
        case BlobSkin::Link: return 11;
        case BlobSkin::Ganondorf: return 12;
        case BlobSkin::RedCap: return 13;
        case BlobSkin::GreenCap: return 14;
        case BlobSkin::GoldCap: return 15;
        case BlobSkin::VioletCap: return 16;
        default: return -1;
    }
}

enum class CostumeCut { Overalls, Gala, Stage, Tie, Shell, Tunic, Armor, Gradient };
struct Costume
{
    CostumeCut cut;
    Color top, bottom, accent;
};

const Costume costumes[costumeCount] = {
    {CostumeCut::Overalls, {239,49,54}, {42,113,225}, {255,203,67}},
    {CostumeCut::Overalls, {62,198,72}, {26,62,165}, {255,216,76}},
    {CostumeCut::Overalls, {255,215,28}, {174,62,185}, {245,248,245}},
    {CostumeCut::Overalls, {144,69,209}, {46,38,82}, {255,206,75}},
    {CostumeCut::Gala, {255,147,193}, {224,64,126}, {66,202,237}},
    {CostumeCut::Gala, {255,218,65}, {244,126,38}, {66,202,132}},
    {CostumeCut::Gala, {152,239,220}, {62,170,169}, {238,245,255}},
    {CostumeCut::Stage, {205,31,70}, {41,47,100}, {180,112,246}},
    {CostumeCut::Tie, {139,80,46}, {221,151,93}, {241,47,55}},
    {CostumeCut::Shell, {245,174,43}, {55,134,82}, {255,221,142}},
    {CostumeCut::Tunic, {78,157,66}, {126,78,46}, {246,192,87}},
    {CostumeCut::Armor, {236,98,46}, {255,173,56}, {129,255,119}},
};

Color mixColor(Color top, Color belly, int percent)
{
    const int inverse = 100 - percent;
    return Color((top.r * inverse + belly.r * percent) / 100,
                 (top.g * inverse + belly.g * percent) / 100,
                 (top.b * inverse + belly.b * percent) / 100);
}

// Use the original animation silhouette and shading for every appearance.
SDL_Texture* makeCostumeFrame(SDL_Renderer* renderer, const SDL_Surface& source, const Costume& style)
{
    SDL_Surface* decorated = SDL_CreateRGBSurfaceWithFormat(
        0, source.w, source.h + capHeight, 32, SDL_PIXELFORMAT_ABGR8888);
    if (!decorated)
        return nullptr;

    int headY = 0;
    const int center = source.w / 2;
    while (headY < source.h - 1)
    {
        const auto* row = reinterpret_cast<const SDL_Color*>(
            static_cast<const Uint8*>(source.pixels) + headY * source.pitch);
        if (row[center].a)
            break;
        ++headY;
    }

    for (int y = 0; y < decorated->h; ++y)
    {
        auto* row = reinterpret_cast<SDL_Color*>(static_cast<Uint8*>(decorated->pixels) + y * decorated->pitch);
        for (int x = 0; x < decorated->w; ++x)
        {
            const int dx = x - center;
            const int bodyY = y - capHeight;
            const int capY = bodyY - headY;
            SDL_Color pixel{};
            if (bodyY >= 0)
            {
                const auto* body = reinterpret_cast<const SDL_Color*>(
                    static_cast<const Uint8*>(source.pixels) + bodyY * source.pitch);
                const int height = (bodyY - headY) * 100 / (source.h - headY);
                const int offset = std::abs(dx);
                Color fabric = style.top;
                const Color lining = mixColor(style.top, Color(29,24,41), 48);
                const Color piping = mixColor(style.bottom, Color(255,243,210), 30);
                switch (style.cut)
                {
                    case CostumeCut::Overalls: {
                        if (height >= 70 || (height >= 54 && offset <= 23) ||
                            (height >= 40 && offset >= 12 && offset <= 19))
                            fabric = style.bottom;
                        if ((height == 70 && offset > 22) || (offset == 20 && height >= 45 && height < 56))
                            fabric = piping;
                        if (height > 67 && height < 80 && offset < 10 && (offset == 9 || height == 79))
                            fabric = piping;
                        const int buttonDistance = (offset - 16) * (offset - 16) + (height - 57) * (height - 57);
                        if (buttonDistance <= 13)
                            fabric = buttonDistance <= 8 ? style.accent : lining;
                        if (offset == 15 && height == 56)
                            fabric = Color(255,250,219);
                        break;
                    }
                    case CostumeCut::Gala:
                        if ((height >= 56 && height < 63) || height >= 85)
                            fabric = style.bottom;
                        if (height == 63 || height == 85 || height == 92)
                            fabric = piping;
                        if (height > 64 && offset == (height - 58) / 3)
                            fabric = mixColor(style.top, style.bottom, 30);
                        if (offset + std::abs(height - 46) <= 9)
                            fabric = offset + std::abs(height - 46) <= 6 ? style.accent : piping;
                        if (offset <= 2 && height >= 43 && height <= 45)
                            fabric = Color(246,252,250);
                        break;
                    case CostumeCut::Stage:
                        if (height >= 72 + offset % 9)
                            fabric = style.bottom;
                        if (std::abs(height - (32 + offset / 2)) <= 3)
                            fabric = style.accent;
                        if (std::abs(height - (32 + offset / 2)) == 4 || (height == 89 && offset >= 8))
                            fabric = piping;
                        if ((dx + 13)*(dx + 13) + (height - 44)*(height - 44) < 11)
                            fabric = Color(243,209,241);
                        break;
                    case CostumeCut::Tie:
                        if (offset * offset * 54 + (height - 57)*(height - 57) * 23 < 24000)
                            fabric = style.bottom;
                        if (fabric == style.top && height > 28 && (x * 3 + height * 5) % 17 < 4)
                            fabric = mixColor(style.top, lining, 28);
                        if ((height >= 33 && height <= 41 && offset < 6) ||
                            (height > 41 && height < 70 && offset < 3 + (height - 41) / 5))
                            fabric = height > 53 && dx < 0 ? mixColor(style.accent, lining, 25) : style.accent;
                        if (height == 38 && offset < 4)
                            fabric = mixColor(style.accent, Color(255,204,136), 40);
                        break;
                    case CostumeCut::Shell:
                        if (offset > 16 + height / 10 || height >= 85)
                        {
                            fabric = style.bottom;
                            if ((height + offset / 3) % 15 <= 1)
                                fabric = piping;
                        }
                        else if (height >= 33 && offset < 16 && (height % 13 < 3))
                            fabric = style.accent;
                        if (height > 23 && height < 28 && offset > 11)
                            fabric = Color(178,63,35);
                        break;
                    case CostumeCut::Tunic:
                        if (height >= 60 && height <= 68)
                            fabric = offset < 6 ? style.accent : style.bottom;
                        if (height >= 62 && height <= 66 && offset < 3)
                            fabric = style.bottom;
                        else if (height >= 34 && height < 58 && std::abs(dx - (height - 46)) < 3)
                            fabric = style.bottom;
                        if (height == 72 || height == 83 || (height > 68 && offset == 9))
                            fabric = mixColor(style.top, Color(177,204,106), 43);
                        if (height >= 88)
                            fabric = style.bottom;
                        break;
                    case CostumeCut::Armor:
                        if (height < 38)
                        {
                            fabric = Color(208,48,52);
                            const int visorY = height - 25 + offset / 5;
                            if (offset < 23 && std::abs(visorY) <= 6)
                                fabric = std::abs(visorY) <= 4 ? style.accent : Color(50,44,59);
                        }
                        else if (height >= 48 + offset / 3)
                        {
                            fabric = style.bottom;
                            if ((height + offset / 3) % 17 <= 2)
                                fabric = Color(118,51,39);
                            else if ((height + offset / 3) % 17 <= 4)
                                fabric = piping;
                            if (height > 57 && height < 70 && (offset > 20 && offset < 23))
                                fabric = style.accent;
                        }
                        break;
                    case CostumeCut::Gradient:
                        fabric = mixColor(style.top, style.bottom,
                                          std::max(0, std::min(100, (height - 10) * 100 / 65)));
                        break;
                }
                const int shade = 80 + body[x].r * 175 / 255;
                pixel = {Uint8(fabric.r * shade / 255), Uint8(fabric.g * shade / 255),
                         Uint8(fabric.b * shade / 255), body[x].a};
            }
            // Rounded crown and a short, plain brim. Both follow the animated head.
            const int crown = dx * dx * 100 / (25 * 25) + capY * capY * 100 / (11 * 11);
            const int brimY = capY - 5;
            const int brim = dx * dx * 100 / (29 * 29) + brimY * brimY * 100 / (4 * 4);
            if (style.cut == CostumeCut::Overalls && ((capY <= 5 && crown <= 100) || brim <= 100))
            {
                const int sheen = std::max(0, 18 - std::abs(dx + 8) * 2);
                const int shade = brim <= 100 ? (brimY <= -1 ? 224 : 173) :
                                  std::min(255, 245 - (capY + 11) * 3 + sheen);
                pixel = {Uint8(style.top.r * shade / 255), Uint8(style.top.g * shade / 255),
                         Uint8(style.top.b * shade / 255), 255};
            }
            if (style.cut == CostumeCut::Gala && dx >= -17 && dx <= 17 &&
                capY >= -11 + std::min(std::abs(dx + 13), std::min(std::abs(dx), std::abs(dx - 13))) &&
                capY <= 4)
            {
                Color band = mixColor(style.accent, Color(255,235,163), 56);
                if (capY >= 2)
                    band = mixColor(band, Color(68,65,88), 26);
                if (std::abs(dx) + std::abs(capY + 3) < 4)
                    band = style.accent;
                pixel = {band.r, band.g, band.b, 255};
            }
            // An asymmetric, folded cloth hood with a pointed drooping tail.
            if (style.cut == CostumeCut::Tunic && dx >= -23 && dx <= 34)
            {
                const int top = dx < 4 ? -14 + (4-dx)*(4-dx)/72 : -14 + (dx-4)*(dx-4)/42;
                const int bottom = dx < 13 ? 3 + dx/8 : 5 + (dx-13)/7;
                if (capY >= top && capY <= bottom)
                {
                    const Color seam = mixColor(style.top, Color(191,207,119), 38);
                    const int fold = -5 + std::max(0, dx)/4;
                    const Color fabric = std::abs(capY - fold) <= 1 ? seam :
                                         capY >= bottom-3 ? Color(39,79,41) : style.top;
                    const int shade = std::min(255, 223 + std::max(0, 22 - std::abs(dx+7)));
                    pixel = {Uint8(fabric.r * shade / 255), Uint8(fabric.g * shade / 255),
                             Uint8(fabric.b * shade / 255), 255};
                }
            }
            row[x] = pixel;
        }
    }
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, decorated);
    SDL_FreeSurface(decorated);
    if (texture)
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    return texture;
}
}

void RenderManagerSDL::init(int xResolution, int yResolution, bool fullscreen)
{
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");

	// Set modesetting
	Uint32 screenFlags = 0;
#ifdef __SWITCH__
	screenFlags |= SDL_WINDOW_FULLSCREEN;
#else
	if (fullscreen)
	{
		screenFlags |= SDL_WINDOW_FULLSCREEN;
	}
	else
	{
		screenFlags |= SDL_WINDOW_RESIZABLE;
	}
#endif
	// Create window
	mWindow = SDL_CreateWindow(AppTitle,
		SDL_WINDOWPOS_UNDEFINED,
		SDL_WINDOWPOS_UNDEFINED,
		#ifdef BLOBBY_SWITCH2
        1920,1080,
#else
        xResolution,yResolution,
#endif
        screenFlags);

#if !(defined __SWITCH__) && !(defined BUILD_MACOS_BUNDLE)
	// Set icon
	SDL_Surface* icon = loadSurface("Icon.bmp");
	SDL_SetColorKey(icon, SDL_TRUE,
			SDL_MapRGB(icon->format, 0, 0, 0));
	SDL_SetWindowIcon(mWindow, icon);
	SDL_FreeSurface(icon);
#endif

	// Create renderer to draw in window
#ifdef __SWITCH__
	mRenderer = SDL_CreateRenderer(mWindow, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
#else
	mRenderer = SDL_CreateRenderer(mWindow, -1, 0);
#endif

#ifdef BLOBBY_SWITCH2
    if (!mWindow || !mRenderer)
        throw std::runtime_error(std::string("SDL video initialization: ") + SDL_GetError());
#endif
	// Hide mousecursor
	SDL_ShowCursor(0);

	// Create rendertarget to make window resizeable
	mRenderTarget = SDL_CreateTexture(mRenderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, xResolution, yResolution);

	// Load all textures and surfaces to render the game
	SDL_Surface* tmpSurface;

	// Create a 1x1 black surface which will be scaled to draw an overlay
	tmpSurface = SDL_CreateRGBSurface(0, 1, 1, 32,
			0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
	// Because of SDL bug we can't check at the moment if color mod is available... no risk no fun ;)
	SDL_FillRect(tmpSurface, nullptr, SDL_MapRGB(tmpSurface->format, 255, 255, 255));
	mOverlayTexture = SDL_CreateTextureFromSurface(mRenderer, tmpSurface);
	SDL_FreeSurface(tmpSurface);

	// Create marker texture for mouse and ball
	tmpSurface = SDL_CreateRGBSurface(0, 5, 5, 32,
			0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
	SDL_FillRect(tmpSurface, nullptr, SDL_MapRGB(tmpSurface->format, 255, 255, 255));
	mMarker[0] = SDL_CreateTextureFromSurface(mRenderer, tmpSurface);
	SDL_FillRect(tmpSurface, nullptr, SDL_MapRGB(tmpSurface->format, 0, 0, 0));
	mMarker[1] = SDL_CreateTextureFromSurface(mRenderer, tmpSurface);
	SDL_FreeSurface(tmpSurface);

	// Load background
	tmpSurface = loadSurface("backgrounds/strand2.bmp");
	mBackground = SDL_CreateTextureFromSurface(mRenderer, tmpSurface);
	BufferedImage* bgImage = new BufferedImage;
	bgImage->w = tmpSurface->w;
	bgImage->h = tmpSurface->h;
	bgImage->sdlImage = mBackground;
	SDL_FreeSurface(tmpSurface);
	mImageMap["background"] = bgImage;

	// Load ball
	for (int i = 1; i <= 16; ++i)
	{
		char filename[64];
		sprintf(filename, "gfx/ball%02d.bmp", i);
		tmpSurface = loadSurface(filename);
		SDL_SetColorKey(tmpSurface, SDL_TRUE,
				SDL_MapRGB(tmpSurface->format, 0, 0, 0));

		SDL_Texture *ballTexture = SDL_CreateTextureFromSurface(mRenderer, tmpSurface);
		SDL_FreeSurface(tmpSurface);
		mBall.push_back(ballTexture);
	}

	// Load ball shadow
	tmpSurface = loadSurface("gfx/schball.bmp");
	SDL_SetColorKey(tmpSurface, SDL_TRUE,
			SDL_MapRGB(tmpSurface->format, 0, 0, 0));

	SDL_SetSurfaceAlphaMod(tmpSurface, 127);
	mBallShadow = SDL_CreateTextureFromSurface(mRenderer, tmpSurface);
	SDL_FreeSurface(tmpSurface);

#ifdef BLOBBY_MODERN_UI
    const char* auraFile = "gfx/campaign-aura.bmp";
    if (FileSystem::getSingleton().exists(auraFile))
    {
        SDL_Surface* aura = loadSurface(auraFile);
        if (aura && aura->w == 505 && aura->h == 121)
        {
            mCampaignAura = SDL_CreateTextureFromSurface(mRenderer, aura);
            if (mCampaignAura) SDL_SetTextureBlendMode(mCampaignAura, SDL_BLENDMODE_BLEND);
        }
        SDL_FreeSurface(aura);
    }
    const char* profileFile = "gfx/royal-profiles.bmp";
    if (FileSystem::getSingleton().exists(profileFile))
    {
        SDL_Surface* profiles = loadSurface(profileFile);
        const auto rows = profiles->h / profileHeight;
        if (profiles->w == profileWidth * profileFrameCount && profiles->h % profileHeight == 0 &&
            rows >= royalProfileCount && rows <= profileSpriteCount)
        {
            mProfileSprites = SDL_CreateTextureFromSurface(mRenderer, profiles);
            if (mProfileSprites)
            {
                mProfileSpriteRows = rows;
                SDL_SetTextureBlendMode(mProfileSprites, SDL_BLENDMODE_BLEND);
            }
        }
        SDL_FreeSurface(profiles);
    }
#endif

	// Load blobby and shadows surface
	// Load streamed textures for coloring
	for (int i = 1; i <= 5; ++i)
	{
		// Load blobby surface
		char filename[64];
		sprintf(filename, "gfx/blobbym%d.bmp", i);
		SDL_Surface* blobImage = loadSurface(filename);
		SDL_Surface* formattedBlobImage = SDL_ConvertSurfaceFormat(blobImage, SDL_PIXELFORMAT_ABGR8888, 0);
		SDL_FreeSurface(blobImage);

		SDL_SetColorKey(formattedBlobImage, SDL_TRUE,
				SDL_MapRGB(formattedBlobImage->format, 0, 0, 0));
		for(int j = 0; j < formattedBlobImage->w * formattedBlobImage->h; j++)
		{
			SDL_Color* pixel = &(((SDL_Color*)formattedBlobImage->pixels)[j]);
			if (!(pixel->r | pixel->g | pixel->b))
			{
				pixel->a = 0;
			}
		}

		mStandardBlob.push_back(formattedBlobImage);
#ifdef BLOBBY_MODERN_UI
        for (int costume = 0; costume < costumeCount; ++costume)
            mCostumeFrames[costume][i - 1] = makeCostumeFrame(mRenderer, *formattedBlobImage, costumes[costume]);
#endif

		// Load blobby shadow surface
		sprintf(filename, "gfx/sch1%d.bmp", i);
		SDL_Surface* blobShadow = loadSurface(filename);
		SDL_Surface* formatedBlobShadowImage = SDL_ConvertSurfaceFormat(blobShadow, SDL_PIXELFORMAT_ABGR8888, 0);
		SDL_FreeSurface(blobShadow);

		SDL_SetSurfaceAlphaMod(formatedBlobShadowImage, 127);
		SDL_SetColorKey(formatedBlobShadowImage, SDL_TRUE, SDL_MapRGB(formatedBlobShadowImage->format, 0, 0, 0));
		for(int j = 0; j < formatedBlobShadowImage->w * formatedBlobShadowImage->h; j++)
		{
			SDL_Color* pixel = &(((SDL_Color*)formatedBlobShadowImage->pixels)[j]);
			if (!(pixel->r | pixel->g | pixel->b))
			{
				pixel->a = 0;
			} else {
				pixel->a = 127;
			}
		}

		mStandardBlobShadow.push_back(formatedBlobShadowImage);

		// Prepare blobby textures
		SDL_Texture* leftBlobTex = SDL_CreateTexture(mRenderer,
				SDL_PIXELFORMAT_ABGR8888,
				SDL_TEXTUREACCESS_STREAMING,
				formattedBlobImage->w, formattedBlobImage->h);
		SDL_SetTextureBlendMode(leftBlobTex, SDL_BLENDMODE_BLEND);
		SDL_UpdateTexture(leftBlobTex, nullptr, formattedBlobImage->pixels, formattedBlobImage->pitch);

		mLeftBlob.emplace_back(
				leftBlobTex,
				Color(255, 255, 255));

		SDL_Texture* rightBlobTex = SDL_CreateTexture(mRenderer,
				SDL_PIXELFORMAT_ABGR8888,
				SDL_TEXTUREACCESS_STREAMING,
				formattedBlobImage->w, formattedBlobImage->h);
		SDL_SetTextureBlendMode(rightBlobTex, SDL_BLENDMODE_BLEND);
		SDL_UpdateTexture(rightBlobTex, nullptr, formattedBlobImage->pixels, formattedBlobImage->pitch);

		mRightBlob.emplace_back(
				rightBlobTex,
				Color(255, 255, 255));

		// Prepare blobby shadow textures
		SDL_Texture* leftBlobShadowTex = SDL_CreateTexture(mRenderer,
				SDL_PIXELFORMAT_ABGR8888,
				SDL_TEXTUREACCESS_STREAMING,
				formatedBlobShadowImage->w, formatedBlobShadowImage->h);
		SDL_SetTextureBlendMode(leftBlobShadowTex, SDL_BLENDMODE_BLEND);
		mLeftBlobShadow.emplace_back(
				leftBlobShadowTex,
				Color(255, 255, 255));
		SDL_UpdateTexture(leftBlobShadowTex, nullptr, formatedBlobShadowImage->pixels, formatedBlobShadowImage->pitch);

		SDL_Texture* rightBlobShadowTex = SDL_CreateTexture(mRenderer,
				SDL_PIXELFORMAT_ABGR8888,
				SDL_TEXTUREACCESS_STREAMING,
				formatedBlobShadowImage->w, formatedBlobShadowImage->h);
		SDL_SetTextureBlendMode(rightBlobShadowTex, SDL_BLENDMODE_BLEND);
		mRightBlobShadow.emplace_back(
				rightBlobShadowTex,
				Color(255, 255, 255));
		SDL_UpdateTexture(rightBlobShadowTex, nullptr, formatedBlobShadowImage->pixels, formatedBlobShadowImage->pitch);
	}

	// Load font
	for (int i = 0; i <= 58; ++i)
	{
		char filename[64];
		sprintf(filename, "gfx/font%02d.bmp", i);
		SDL_Surface* tempFont = loadSurface(filename);

		SDL_SetColorKey(tempFont, SDL_TRUE, SDL_MapRGB(tempFont->format, 0, 0, 0));
		mFont.push_back(SDL_CreateTextureFromSurface(mRenderer, tempFont));
		SDL_Surface* tempFont2 = highlightSurface(tempFont, 60);
		mHighlightFont.push_back(SDL_CreateTextureFromSurface(mRenderer, tempFont2));
		SDL_FreeSurface(tempFont);
		SDL_FreeSurface(tempFont2);
	}

	// Load blood surface
	SDL_Surface* blobStandardBlood = loadSurface("gfx/blood.bmp");
	SDL_Surface* formatedBlobStandardBlood = SDL_ConvertSurfaceFormat(blobStandardBlood, SDL_PIXELFORMAT_ABGR8888, 0);
	SDL_FreeSurface(blobStandardBlood);

	SDL_SetColorKey(formatedBlobStandardBlood, SDL_TRUE, SDL_MapRGB(formatedBlobStandardBlood->format, 0, 0, 0));
	for(int j = 0; j < formatedBlobStandardBlood->w * formatedBlobStandardBlood->h; j++)
	{
		SDL_Color* pixel = &(((SDL_Color*)formatedBlobStandardBlood->pixels)[j]);
		if (!(pixel->r | pixel->g | pixel->b))
		{
			pixel->a = 0;
		} else {
			pixel->a = 255;
		}
	}

	mStandardBlobBlood = formatedBlobStandardBlood;

	// Create streamed textures for blood
	SDL_Texture* leftBlobBlood = SDL_CreateTexture(mRenderer,
			SDL_PIXELFORMAT_ABGR8888,
			SDL_TEXTUREACCESS_STREAMING,
			formatedBlobStandardBlood->w, formatedBlobStandardBlood->h);
	SDL_SetTextureBlendMode(leftBlobBlood, SDL_BLENDMODE_BLEND);
	mLeftBlobBlood = DynamicColoredTexture(
			leftBlobBlood,
			Color(255, 0, 0));
	SDL_UpdateTexture(leftBlobBlood, nullptr, formatedBlobStandardBlood->pixels, formatedBlobStandardBlood->pitch);

	SDL_Texture* rightBlobBlood = SDL_CreateTexture(mRenderer,
			SDL_PIXELFORMAT_ABGR8888,
			SDL_TEXTUREACCESS_STREAMING,
			formatedBlobStandardBlood->w, formatedBlobStandardBlood->h);
	SDL_SetTextureBlendMode(rightBlobBlood, SDL_BLENDMODE_BLEND);
	mRightBlobBlood = DynamicColoredTexture(
			rightBlobBlood,
			Color(255, 0, 0));
	SDL_UpdateTexture(rightBlobBlood, nullptr, formatedBlobStandardBlood->pixels, formatedBlobStandardBlood->pitch);

SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
}

RenderManagerSDL::~RenderManagerSDL()
{
	SDL_DestroyTexture(mOverlayTexture);
	SDL_DestroyTexture(mRenderTarget);

	for(auto& i : mMarker) {
		SDL_DestroyTexture(i);
	}

	for(auto& i : mBall)
		SDL_DestroyTexture(i);

	SDL_DestroyTexture(mBallShadow);

	for (unsigned int i = 0; i < mStandardBlob.size(); ++i)
	{
		SDL_FreeSurface(mStandardBlob[i]);
		SDL_FreeSurface(mStandardBlobShadow[i]);
		SDL_DestroyTexture(mLeftBlob[i].mSDLsf);
		SDL_DestroyTexture(mLeftBlobShadow[i].mSDLsf);
		SDL_DestroyTexture(mRightBlob[i].mSDLsf);
		SDL_DestroyTexture(mRightBlobShadow[i].mSDLsf);
	}

	SDL_FreeSurface(mStandardBlobBlood);
	SDL_DestroyTexture(mLeftBlobBlood.mSDLsf);
	SDL_DestroyTexture(mRightBlobBlood.mSDLsf);

	for (unsigned int i = 0; i < mFont.size(); ++i)
	{
		SDL_DestroyTexture(mFont[i]);
		SDL_DestroyTexture(mHighlightFont[i]);
	}

	for(const auto& image : mImageMap) {
		SDL_DestroyTexture(image.second->sdlImage);
		delete image.second;
	}

	for (const auto& frames : mCostumeFrames)
        for (auto* texture : frames)
            if (texture)
                SDL_DestroyTexture(texture);
    for (const auto& gradient : mGradients)
        for (auto* texture : gradient.frames)
            if (texture)
                SDL_DestroyTexture(texture);
    if (mProfileSprites) SDL_DestroyTexture(mProfileSprites);
    if (mCampaignAura) SDL_DestroyTexture(mCampaignAura);
    if (mHueWheel) SDL_DestroyTexture(mHueWheel);
    if (mColorSquare) SDL_DestroyTexture(mColorSquare);
    SDL_DestroyRenderer(mRenderer);
	SDL_DestroyWindow(mWindow);
}

bool RenderManagerSDL::setBackground(const std::string& filename)
{
	try
	{
		SDL_Surface *tempBackgroundSurface = loadSurface(filename);
		SDL_Texture *tempBackgroundTexture = SDL_CreateTextureFromSurface(mRenderer, tempBackgroundSurface);
		BufferedImage* oldBackground = mImageMap["background"];
		SDL_DestroyTexture(oldBackground->sdlImage);
		delete oldBackground;

		BufferedImage* newImage = new BufferedImage;
		newImage->w = tempBackgroundSurface->w;
		newImage->h = tempBackgroundSurface->h;
		newImage->sdlImage = tempBackgroundTexture;
		SDL_FreeSurface(tempBackgroundSurface);
		mBackground = newImage->sdlImage;
		mImageMap["background"] = newImage;
	}
	catch (const FileLoadException&)
	{
		return false;
	}
	return true;
}

void RenderManagerSDL::setBlobColor(int player, Color color)
{
	if (color != mBlobColor[player]) {
		mBlobColor[player] = color;
	} else {
		return;
	}

	DynamicColoredTexture* handledBlobBlood;

	if (player == LEFT_PLAYER)
	{
		handledBlobBlood = &mLeftBlobBlood;
	}
	if (player == RIGHT_PLAYER)
	{
		handledBlobBlood = &mRightBlobBlood;
	}

	SDL_Surface* tempSurface = colorSurface(mStandardBlobBlood, mBlobColor[player]);
	SDL_UpdateTexture(handledBlobBlood->mSDLsf, nullptr, tempSurface->pixels, tempSurface->pitch);
	SDL_FreeSurface(tempSurface);
}


void RenderManagerSDL::colorizeBlobs(int player, int frame)
{
	std::vector<DynamicColoredTexture> *handledBlob = nullptr;
	std::vector<DynamicColoredTexture> *handledBlobShadow = nullptr;

	if (player == LEFT_PLAYER)
	{
		handledBlob = &mLeftBlob;
		handledBlobShadow = &mLeftBlobShadow;
	}
	if (player == RIGHT_PLAYER)
	{
		handledBlob = &mRightBlob;
		handledBlobShadow = &mRightBlobShadow;
	}

	if( (*handledBlob)[frame].mColor != mBlobColor[player])
	{
		SDL_Surface* tempSurface = colorSurface(mStandardBlob[frame], mBlobColor[player]);
		SDL_UpdateTexture((*handledBlob)[frame].mSDLsf, nullptr, tempSurface->pixels, tempSurface->pitch);
		SDL_FreeSurface(tempSurface);

		SDL_Surface* tempSurface2 = colorSurface(mStandardBlobShadow[frame], mBlobColor[player]);
		SDL_UpdateTexture((*handledBlobShadow)[frame].mSDLsf, nullptr, tempSurface2->pixels, tempSurface2->pitch);
		SDL_FreeSurface(tempSurface2);

		(*handledBlob)[frame].mColor = mBlobColor[player];
	}
}


void RenderManagerSDL::showShadow(bool shadow)
{
	mShowShadow = shadow;
}

void RenderManagerSDL::drawText(const std::string& text, Vector2 position, unsigned int flags)
{
    SDL_SetRenderTarget(mRenderer,mRenderTarget);
	drawTextImpl(text, position, flags);
}

void RenderManagerSDL::drawTextImpl(const std::string& text, Vector2 position, unsigned int flags)
{
	int FontSize = (flags & TF_SMALL_FONT ? FONT_WIDTH_SMALL : FONT_WIDTH_NORMAL);
	int length = 0;

	for (auto iter = text.cbegin(); iter != text.cend(); )
	{
		int index = getNextFontIndex(iter);

		if (flags & TF_OBFUSCATE)
			index = FONT_INDEX_ASTERISK;

		SDL_Rect charRect;
		charRect.x = lround(position.x) + length;
		charRect.y = lround(position.y);

		if (flags & TF_SMALL_FONT)
		{
			charRect.w = FONT_WIDTH_SMALL;
			charRect.h = FONT_WIDTH_SMALL;
			if (flags & TF_HIGHLIGHT)
			{
				SDL_RenderCopy(mRenderer, mHighlightFont[index], nullptr, &charRect);
			}
			else
			{
				SDL_RenderCopy(mRenderer,mFont[index], nullptr, &charRect);
			}
		}
		else
		{
			if (flags & TF_HIGHLIGHT)
			{
				SDL_QueryTexture(mHighlightFont[index], nullptr, nullptr, &charRect.w, &charRect.h);
				SDL_RenderCopy(mRenderer, mHighlightFont[index], nullptr, &charRect);
			}
			else
			{
				SDL_QueryTexture(mHighlightFont[index], nullptr, nullptr, &charRect.w, &charRect.h);
				SDL_RenderCopy(mRenderer,mFont[index], nullptr, &charRect);
			}
		}

		length += FontSize;
	}
}

void RenderManagerSDL::drawImage(const std::string& filename, Vector2 position, Vector2 size)
{
    SDL_SetRenderTarget(mRenderer,mRenderTarget);
	BufferedImage* imageBuffer = mImageMap[filename];

	if (!imageBuffer)
	{
		imageBuffer = new BufferedImage;
		SDL_Surface* tmpSurface = loadSurface(filename);
		SDL_SetColorKey(tmpSurface, SDL_TRUE,
				SDL_MapRGB(tmpSurface->format, 0, 0, 0));
		imageBuffer->sdlImage = SDL_CreateTextureFromSurface(mRenderer, tmpSurface);
		imageBuffer->w = tmpSurface->w;
		imageBuffer->h = tmpSurface->h;
		SDL_FreeSurface(tmpSurface);
		mImageMap[filename] = imageBuffer;
	}

	if (size == Vector2(0,0))
	{
		// No scaling
		const SDL_Rect blitRect = {
			(short)lround(position.x - float(imageBuffer->w) / 2.0),
			(short)lround(position.y - float(imageBuffer->h) / 2.0),
			(short)imageBuffer->w,
			(short)imageBuffer->h
		};
		SDL_RenderCopy(mRenderer, imageBuffer->sdlImage, nullptr, &blitRect);
	}
	else
	{
		// Scaling
		const SDL_Rect blitRect = {
			(short)lround(position.x - float(size.x) / 2.0),
			(short)lround(position.y - float(size.y) / 2.0),
			(short)size.x,
			(short)size.y
		};
		SDL_RenderCopy(mRenderer, imageBuffer->sdlImage, nullptr, &blitRect);
	}

}

void RenderManagerSDL::drawOverlay(float opacity, Vector2 pos1, Vector2 pos2, Color col)
{
    SDL_SetRenderTarget(mRenderer,mRenderTarget);
	SDL_Rect ovRect;
	ovRect.x = (int)lround(pos1.x);
	ovRect.y = (int)lround(pos1.y);
	ovRect.w = (int)lround(pos2.x - pos1.x);
	ovRect.h = (int)lround(pos2.y - pos1.y);
	SDL_SetTextureAlphaMod(mOverlayTexture, lround(opacity * 255));
	SDL_SetTextureColorMod(mOverlayTexture, col.r, col.g, col.b);
	SDL_RenderCopy(mRenderer, mOverlayTexture, nullptr, &ovRect);
}

void RenderManagerSDL::drawColorWheel(const Vector2& center, float hue, float sat, float value)
{
    SDL_SetRenderTarget(mRenderer, mRenderTarget);
    constexpr int diameter = colorWheelRadius * 2;
    constexpr int squareSize = colorSquareHalf * 2;
    const int cx = std::lround(center.x), cy = std::lround(center.y);
    if (!mHueWheel)
    {
        mHueWheel = SDL_CreateTexture(mRenderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC,
                                      diameter, diameter);
        if (mHueWheel)
        {
            std::vector<SDL_Color> pixels(diameter * diameter);
            for (int y = 0; y < diameter; ++y)
                for (int x = 0; x < diameter; ++x)
                {
                    const float dx = x - colorWheelRadius + 0.5f, dy = y - colorWheelRadius + 0.5f;
                    const float radius = std::sqrt(dx * dx + dy * dy);
                    const float alpha = colorUnit(std::min(colorWheelRadius - radius, radius - colorWheelInnerRadius));
                    const auto rgb = wheelColor({wheelHue(dx, dy), 1, 1});
                    pixels[y * diameter + x] = {rgb.r, rgb.g, rgb.b, Uint8(alpha * 255)};
                }
            SDL_UpdateTexture(mHueWheel, nullptr, pixels.data(), diameter * sizeof(SDL_Color));
            SDL_SetTextureBlendMode(mHueWheel, SDL_BLENDMODE_BLEND);
        }
    }
    if (!mColorSquare)
        mColorSquare = SDL_CreateTexture(mRenderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING,
                                         squareSize, squareSize);
    const int hueIndex = static_cast<int>(hue);
    if (mColorSquare && hueIndex != mSquareHue)
    {
        std::vector<SDL_Color> pixels(squareSize * squareSize);
        for (int y = 0; y < squareSize; ++y)
            for (int x = 0; x < squareSize; ++x)
            {
                const auto rgb = wheelColor({static_cast<float>(hueIndex), x / (squareSize - 1.0f),
                                             1 - y / (squareSize - 1.0f)});
                pixels[y * squareSize + x] = {rgb.r, rgb.g, rgb.b, 255};
            }
        if (SDL_UpdateTexture(mColorSquare, nullptr, pixels.data(), squareSize * sizeof(SDL_Color)) == 0)
            mSquareHue = hueIndex;
    }
    const SDL_Rect wheel{cx - colorWheelRadius, cy - colorWheelRadius, diameter, diameter};
    const SDL_Rect square{cx - colorSquareHalf, cy - colorSquareHalf, squareSize, squareSize};
    if (mHueWheel) SDL_RenderCopy(mRenderer, mHueWheel, nullptr, &wheel);
    if (mColorSquare) SDL_RenderCopy(mRenderer, mColorSquare, nullptr, &square);

    const float radians = hue * 0.01745329252f;
    const int radius = (colorWheelRadius + colorWheelInnerRadius) / 2;
    const SDL_Rect hueMarker{cx + int(std::sin(radians) * radius) - 5,
                             cy - int(std::cos(radians) * radius) - 5, 11, 11};
    const SDL_Rect svMarker{square.x + int(sat * (squareSize - 1)) - 4,
                            square.y + int((1-value) * (squareSize - 1)) - 4, 9, 9};
    SDL_SetRenderDrawColor(mRenderer, 15, 18, 25, 255);
    SDL_RenderDrawRect(mRenderer, &hueMarker);
    SDL_RenderDrawRect(mRenderer, &svMarker);
    const SDL_Rect innerHue{hueMarker.x+1,hueMarker.y+1,hueMarker.w-2,hueMarker.h-2};
    const SDL_Rect innerSv{svMarker.x+1,svMarker.y+1,svMarker.w-2,svMarker.h-2};
    SDL_SetRenderDrawColor(mRenderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(mRenderer, &innerHue);
    SDL_RenderDrawRect(mRenderer, &innerSv);
}

void RenderManagerSDL::setBlobSkin(int player, BlobSkin skin, Color top, Color belly)
{
    mBlobSkins[player] = skin;
    mBlobTops[player] = top;
    mBlobBellies[player] = belly;
}

bool RenderManagerSDL::drawCostume(BlobSkin skin, int frame, SDL_Rect position, int slot, Color top, Color belly, bool outline)
{
    if (skin == BlobSkin::Classic || skin == BlobSkin::RetiredTrailCrew)
        return false;
    position.y -= capHeight;
    position.h += capHeight;
    const int row = profileSpriteRow(skin);
    if (mProfileSprites && row >= 0 && row < mProfileSpriteRows)
    {
        const SDL_Rect source{frame * profileWidth, row * profileHeight, profileWidth, profileHeight};
        const auto flip = slot % MAX_PLAYERS == RIGHT_PLAYER ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        if (skin == BlobSkin::Ganondorf && mCampaignAura)
        {
            const SDL_Rect auraFrame{int(SDL_GetTicks() / 95 % 5) * 101, 0, 101, 121};
            const SDL_Rect auraPosition{position.x - 13 * position.w / 75, position.y - 10 * position.h / 105,
                101 * position.w / 75, 121 * position.h / 105};
            SDL_RenderCopyEx(mRenderer, mCampaignAura, &auraFrame, &auraPosition, 0, nullptr, flip);
        }
        drawBlobTexture(mProfileSprites, position, outline, &source, flip);
        return true;
    }
    if (skin >= BlobSkin::Yoshi)
        return false;

    SDL_Texture* texture;
    if (skin == BlobSkin::Gradient)
    {
        auto& cached = mGradients[slot];
        if (cached.top != top || cached.belly != belly)
        {
            for (auto*& old : cached.frames)
            {
                if (old)
                    SDL_DestroyTexture(old);
                old = nullptr;
            }
            cached.top = top;
            cached.belly = belly;
        }
        auto*& frameTexture = cached.frames[frame];
        if (!frameTexture)
            frameTexture = makeCostumeFrame(mRenderer, *mStandardBlob[frame],
                                           {CostumeCut::Gradient, top, belly, Color()});
        texture = frameTexture;
    }
    else
    {
        // Gradient keeps its saved numeric ID, but has no preset texture slot.
        const int costume = static_cast<int>(skin) - 1 - (skin > BlobSkin::RetiredTrailCrew) - (skin > BlobSkin::Gradient);
        texture = mCostumeFrames[costume][frame];
    }
    if (!texture)
        return false;
    drawBlobTexture(texture, position, outline);
    return true;
}

void RenderManagerSDL::drawBlobTexture(SDL_Texture* texture, SDL_Rect position, bool outline,
                                       const SDL_Rect* source, SDL_RendererFlip flip)
{
    if (outline)
    {
        SDL_SetTextureColorMod(texture, 18, 18, 22);
        for (int dy = -2; dy <= 2; dy += 2)
            for (int dx = -2; dx <= 2; dx += 2)
            {
                SDL_Rect edge = position;
                edge.x += dx;
                edge.y += dy;
                SDL_RenderCopyEx(mRenderer, texture, source, &edge, 0, nullptr, flip);
            }
        SDL_SetTextureColorMod(texture, 255, 255, 255);
    }
    SDL_RenderCopyEx(mRenderer, texture, source, &position, 0, nullptr, flip);
}

void RenderManagerSDL::drawBlob(const Vector2& pos, const Color& col, BlobSkin skin, Color belly, bool outline)
{
    SDL_SetRenderTarget(mRenderer,mRenderTarget);
    if (drawCostume(skin, 0, blobRect(pos), MAX_PLAYERS + (pos.x >= 400), col, belly, outline))
        return;
	SDL_Rect position;
	position.x = (int)lround(pos.x);
	position.y = (int)lround(pos.y);

	static int toDraw = 0;

	setBlobColor(toDraw, col);
	/// \todo this recolores the current frame (0)
	/// + shadows; that's not exactly what we want
	colorizeBlobs(toDraw, 0);


	//  Second dirty workaround in the function to have the right position of blobs in the GUI
	position.x = position.x - (int)(75/2);
	position.y = position.y - (int)(89/2);

	if(toDraw == 1)
	{
		SDL_QueryTexture(mRightBlob[0].mSDLsf, nullptr, nullptr, &position.w, &position.h);
		drawBlobTexture(mRightBlob[0].mSDLsf, position, outline);
		toDraw = 0;
	}
	else
	{
		SDL_QueryTexture(mLeftBlob[0].mSDLsf, nullptr, nullptr, &position.w, &position.h);
		drawBlobTexture(mLeftBlob[0].mSDLsf, position, outline);
		toDraw = 1;
	}
}

void RenderManagerSDL::drawParticle(const Vector2& pos, int player)
{
    SDL_SetRenderTarget(mRenderer,mRenderTarget);
	SDL_Rect blitRect = {
		(short)lround(pos.x - float(9) / 2.0),
		(short)lround(pos.y - float(9) / 2.0),
		(short)9,
		(short)9,
	};

	DynamicColoredTexture blood = player == LEFT_PLAYER ? mLeftBlobBlood : mRightBlobBlood;

	SDL_RenderCopy(mRenderer, blood.mSDLsf, nullptr, &blitRect);
}

void RenderManagerSDL::refresh()
{
    SDL_SetRenderTarget(mRenderer,nullptr);
    SDL_RenderSetViewport(mRenderer,nullptr);
    int w=0,h=0;
    SDL_GetRendererOutputSize(mRenderer,&w,&h);
    SDL_SetRenderDrawColor(mRenderer,0,0,0,255);
    SDL_RenderClear(mRenderer);
    if(getDisplayMode()==0) {
        SDL_RenderCopy(mRenderer,mRenderTarget,nullptr,nullptr);
    } else {
        DisplayLayout layout{float(w),float(h)};
        SDL_Rect court{int(lround(layout.left)),int(lround(layout.top)),
                       int(lround(800*layout.scale)),int(lround(600*layout.scale))};
        if(getDisplayMode()==1) {
            // Decorative background only: no duplicate ball, players or HUD.
            SDL_SetTextureColorMod(mBackground,65,65,75);
            SDL_RenderCopy(mRenderer,mBackground,nullptr,nullptr);
            SDL_SetTextureColorMod(mBackground,255,255,255);
            // Draw the frame outside the playable image, never crop the court.
            const int line=std::max(2,int(lround(2*layout.scale)));
            SDL_Rect outer{court.x-line,court.y-line,court.w+2*line,court.h+2*line};
            SDL_SetRenderDrawColor(mRenderer,224,187,108,255);
            SDL_RenderFillRect(mRenderer,&outer);
        }
        SDL_RenderCopy(mRenderer,mRenderTarget,nullptr,&court);
    }
    SDL_RenderPresent(mRenderer);
    // Leave the window active between frames: SDL touch event normalization
    // must use output dimensions, not the 800x600 off-screen texture.
}

void RenderManagerSDL::drawGame(const DuelMatchState& gameState)
{
    SDL_SetRenderTarget(mRenderer,mRenderTarget);
	SDL_RenderCopy(mRenderer, mBackground, nullptr, nullptr);

	SDL_Rect position;

	// Ball marker
	position.y = 5;
	position.x = (int)lround(gameState.getBallPosition().x - 2.5);
	position.w = 5;
	position.h = 5;
	SDL_RenderCopy(mRenderer, mMarker[(int)SDL_GetTicks() % 1000 >= 500], nullptr, &position);

	// Mouse marker
	position.y = 590;
	position.x = (int)lround(mMouseMarkerPosition - 2.5);
	position.w = 5;
	position.h = 5;
	SDL_RenderCopy(mRenderer, mMarker[(int)SDL_GetTicks() % 1000 >= 500], nullptr, &position);

	if(mShowShadow)
	{
		// Ball Shadow
		position = ballShadowRect(ballShadowPosition(gameState.getBallPosition()));
		SDL_RenderCopy(mRenderer, mBallShadow, nullptr, &position);

		// Left blob shadow
		position = blobShadowRect(blobShadowPosition(gameState.getBlobPosition(LEFT_PLAYER)));
		int animationState = int(gameState.getBlobState(LEFT_PLAYER)) % 5;
		SDL_RenderCopy(mRenderer, mLeftBlobShadow[animationState].mSDLsf, nullptr, &position);

		// Right blob shadow
		position = blobShadowRect(blobShadowPosition(gameState.getBlobPosition(RIGHT_PLAYER)));
		animationState = int(gameState.getBlobState(RIGHT_PLAYER)) % 5;
		SDL_RenderCopy(mRenderer, mRightBlobShadow[animationState].mSDLsf, nullptr, &position);
	}

	// Restore the rod
	position.x = 400 - 7;
	position.y = 300;
	SDL_Rect rodPosition;
	rodPosition.x = 400 - 7;
	rodPosition.y = 300;
	rodPosition.w = 14;
	rodPosition.h = 300;
	SDL_RenderCopy(mRenderer, mBackground, &rodPosition, &rodPosition);

	// Drawing the Ball
	position = ballRect(gameState.getBallPosition());
	int animationState = int(gameState.getBallRotation() / M_PI / 2 * 16) % 16;
	SDL_RenderCopy(mRenderer, mBall[animationState], nullptr, &position);

	// update blob colors
	int leftFrame = int(gameState.getBlobState(LEFT_PLAYER)) % 5;
	int rightFrame = int(gameState.getBlobState(RIGHT_PLAYER)) % 5;
	colorizeBlobs(LEFT_PLAYER, leftFrame);
	colorizeBlobs(RIGHT_PLAYER, rightFrame);

	// Drawing left blob
	position = blobRect(gameState.getBlobPosition(LEFT_PLAYER));
	if (!drawCostume(mBlobSkins[LEFT_PLAYER], leftFrame, position, LEFT_PLAYER,
                     mBlobTops[LEFT_PLAYER], mBlobBellies[LEFT_PLAYER], mOutline[LEFT_PLAYER]))
        drawBlobTexture(mLeftBlob[leftFrame].mSDLsf, position, mOutline[LEFT_PLAYER]);

	// Drawing right blob
	position = blobRect(gameState.getBlobPosition(RIGHT_PLAYER));
	if (!drawCostume(mBlobSkins[RIGHT_PLAYER], rightFrame, position, RIGHT_PLAYER,
                     mBlobTops[RIGHT_PLAYER], mBlobBellies[RIGHT_PLAYER], mOutline[RIGHT_PLAYER]))
        drawBlobTexture(mRightBlob[rightFrame].mSDLsf, position, mOutline[RIGHT_PLAYER]);
}

