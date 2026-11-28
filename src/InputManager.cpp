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
#include "InputManager.h"

/* includes */
#include <cassert>
#include <iostream>

#include <SDL.h>

#include "BlobbyApp.h"
#include "UserConfig.h"
#include "RenderManager.h"
#include "InputDevice.h"
#include "input_device/JoystickPool.h"

/* implementation */

const unsigned int DOUBLE_CLICK_TIME = 200;

InputManager::InputManager(BlobbyApp* app) : mApp(app)
{
	// joystick
#ifndef BLOBBY_SWITCH2
	SDL_InitSubSystem(SDL_INIT_JOYSTICK);
	SDL_JoystickEventState(SDL_ENABLE);
#endif
	mJoystickPool = std::unique_ptr<JoystickPool>{new JoystickPool()};
#ifndef BLOBBY_SWITCH2
	mJoystickPool->probeJoysticks();
#else
    UserConfig config; config.loadFile("config.xml");
    mControllers.setRumble(config.getBool("rumble",true));
#endif

	mRunning = true;
	mWindowFocus = true;

	/// \todo init properly?
	mLastTextKey = "";
	mLastClickTime = 0;
	mMouseCaptured = false;
}

InputManager::~InputManager() = default;

std::unique_ptr<InputDevice> InputManager::beginGame(PlayerSide side)
{
#ifdef BLOBBY_SWITCH2
    class NativeInput final : public InputDevice {
        PlayerSide player;
    public:
        NativeInput(InputManager* mgr,PlayerSide p):InputDevice(mgr),player(p) {}
        PlayerInputAbs transferInput() override { return mInputManager->controllers().input(player); }
    };
    mControllers.ensurePlayer(side);
    mControllers.blockHeldJump(side);
    return std::unique_ptr<InputDevice>(new NativeInput(this,side));
#endif
	// Move Mouse to center of window
	int windowX = 0;
	int windowY = 0;
	SDL_GetWindowSize(mApp->getWindow(), &windowX, &windowY);
	SDL_WarpMouseInWindow(mApp->getWindow(), windowX / 2, windowY / 2);

	std::string prefix;
	if (side == LEFT_PLAYER)
		prefix = "left_blobby_";

	if (side == RIGHT_PLAYER)
		prefix = "right_blobby_";

	UserConfig config;
	///  \todo we need only read only access here!
	config.loadFile("inputconfig.xml");
	// determine which device is to be used
	std::string device = config.getString(prefix + "device");

	// load config for mouse
	if (device == "mouse")
	{
		int jumpbutton = config.getInteger(prefix + "mouse_jumpbutton");
		float sensitivity = config.getFloat(prefix + "mouse_sensitivity");
		return createMouseInput(this, side, jumpbutton, sensitivity);
	}
	// load config for keyboard

	else if (device == "keyboard")
	{
		SDL_Keycode lkey = SDL_GetKeyFromName((config.getString(prefix + "keyboard_left")).c_str());
		SDL_Keycode rkey = SDL_GetKeyFromName((config.getString(prefix + "keyboard_right")).c_str());
		SDL_Keycode jkey = SDL_GetKeyFromName((config.getString(prefix + "keyboard_jump")).c_str());
		return createKeyboardInput(this, lkey, rkey, jkey);
	}
	// load config for joystick
	else if (device == "joystick")
	{
		JoystickAction laction(config.getString(prefix + "joystick_left"));
		JoystickAction raction(config.getString(prefix + "joystick_right"));
		JoystickAction jaction(config.getString(prefix + "joystick_jump"));
		return createJoystickInput(this, laction, raction, jaction);
	}
	// load config for touch
	else if (device == "touch")
	{
		return createTouchInput(this, side, config.getInteger("blobby_touch_type"));
	}
	else
		std::cerr << "Error: unknown input device: " << device << std::endl;

	return nullptr;
}

void InputManager::updateInput()
{
#ifdef BLOBBY_MODERN_UI
    mMenuBack = false;
#endif
	 mUp = false;
	mDown = false;
	mLeft = false;
	mRight = false;
	mSelect = false;
	mExit = false;
	mClick = false;
    mDoubleClick = false;
	mMouseWheelUp = false;
	mMouseWheelDown = false;
	mUnclick = false;
	mLastMouseButton = -1;

	mLastActionKey = SDLK_UNKNOWN;

	mLastTextKey = "";
	mLastJoyAction = "";
	// Init GUI Events for buffered Input
	SDL_PumpEvents();
	SDL_Event event;
	SDL_JoystickUpdate();

	// process all SDL events
	while (SDL_PollEvent(&event))
	{
		switch (event.type)
		{
			case SDL_QUIT:
				mRunning = false;
				break;
			case SDL_JOYDEVICEADDED:
				mJoystickPool->openJoystick(event.jdevice.which);
				break;
			case SDL_JOYDEVICEREMOVED:
				mJoystickPool->closeJoystick(event.jdevice.which);
				break;
			case SDL_KEYDOWN:
				mLastActionKey = event.key.keysym.sym;
#ifdef BLOBBY_MODERN_UI
                if (event.key.repeat && (mLastActionKey == SDLK_UP || mLastActionKey == SDLK_DOWN ||
                    (!mRepeatMenuSlider && (mLastActionKey == SDLK_LEFT || mLastActionKey == SDLK_RIGHT))))
                    break;
#endif
				switch (event.key.keysym.sym)
				{
					case SDLK_UP:
						mUp = true;
						break;

					case SDLK_DOWN:
						mDown = true;
						break;

					case SDLK_LEFT:
						mLeft = true;
						break;

					case SDLK_RIGHT:
						mRight = true;
						break;

					case SDLK_RETURN:
						mLastTextKey = "return";
					case SDLK_SPACE:
						mSelect = true;
						break;

					case SDLK_ESCAPE:
					case SDLK_AC_BACK:
						mExit = true;
						break;
					case SDLK_BACKSPACE:
						mLastTextKey = "backspace";
						break;
					case SDLK_DELETE:
						mLastTextKey = "del";
						break;
					case SDLK_v:
						// CTRL + v -> Paste
						if ((event.key.keysym.mod & KMOD_CTRL) != 0)
						{
							mLastTextKey = "paste";
						}
						break;

					default:
						break;
				}
				break;

			case SDL_TEXTINPUT:
				mLastTextKey = std::string(event.text.text);
				break;
			// Workaround because SDL has a bug in Version 2.0.1,
			// so that we can't use mouse here
#ifdef BLOBBY_MODERN_UI
            case SDL_FINGERDOWN:
                if (!mTouchHeld)
                {
                    mTouchHeld = true;
                    mTouchPointer = true;
                    mTouchFinger = event.tfinger.fingerId;
                    mTouchPosition = Vector2(event.tfinger.x, event.tfinger.y);
                    mClick = true;
                    mDoubleClick = SDL_GetTicks() - mLastClickTime < DOUBLE_CLICK_TIME;
                    mLastClickTime = SDL_GetTicks();
                }
                break;
            case SDL_FINGERMOTION:
            case SDL_FINGERUP:
                if (mTouchHeld && mTouchFinger == event.tfinger.fingerId)
                {
                    mTouchPosition = Vector2(event.tfinger.x, event.tfinger.y);
                    if (event.type == SDL_FINGERUP) { mTouchHeld = false; mUnclick = true; }
                }
                break;
#endif
#if BLOBBY_ON_DESKTOP
			case SDL_MOUSEBUTTONDOWN:
				mLastMouseButton = event.button.button;
				switch (event.button.button)
				{
					case SDL_BUTTON_LEFT:
						mClick = true;

						if(SDL_GetTicks() - mLastClickTime < DOUBLE_CLICK_TIME )
						{
							mDoubleClick = true;
						}

						mLastClickTime = SDL_GetTicks();
						break;
				}
				break;
#elif BLOBBY_ON_MOBILE && !defined(BLOBBY_MODERN_UI)
			case SDL_FINGERDOWN:
				mClick = true;

				if(SDL_GetTicks() - mLastClickTime < DOUBLE_CLICK_TIME )
				{
						mDoubleClick = true;
				}

				mLastClickTime = SDL_GetTicks();
				break;
#endif
			case SDL_MOUSEWHEEL:
				if (event.wheel.y < 0) {
					mMouseWheelDown = true;
				}
				else
				{
					mMouseWheelUp = true;
				}
				break;

			case SDL_MOUSEBUTTONUP:
				mUnclick = true;
				break;

			case SDL_JOYAXISMOTION:
			case SDL_JOYBUTTONDOWN:
			{
				JoystickAction joyAction(event.jbutton.which,
					JoystickAction::NONE, event.jbutton.button);

				// Handle Axis
				if (event.type == SDL_JOYAXISMOTION)
				{
					if (abs(event.jaxis.value) > 10000)
					{
						if (event.jaxis.value > 0)
							joyAction.number = event.jaxis.axis + 1;

						if (event.jaxis.value < 0)
							joyAction.number = -(event.jaxis.axis + 1);

						joyAction.type = JoystickAction::AXIS;
						mLastJoyAction = joyAction.toString();
					}
				}
				// Handle Buttons
				else if (event.type == SDL_JOYBUTTONDOWN)
				{
#ifdef BLOBBY_MODERN_UI
                    if (event.jbutton.button == 1) mMenuBack = true;
#endif
					joyAction.type = JoystickAction::BUTTON;
					mLastJoyAction = joyAction.toString();
				}

				// SDL reports stick directions both as axes and synthetic buttons.
                // Poll the complete stick once below, so a diagonal cannot
                // become two competing menu actions in the same frame.
                KeyAction menuAction = joyAction.toKeyAction();
#ifdef BLOBBY_SWITCH2
                if (menuAction == KeyAction::UP || menuAction == KeyAction::DOWN ||
                    menuAction == KeyAction::LEFT || menuAction == KeyAction::RIGHT)
                    menuAction = KeyAction::NONE;
#endif
                switch (menuAction)
				{
					case KeyAction::UP:
						mUp = true;
						break;

					case KeyAction::DOWN:
						mDown = true;
						break;

					case KeyAction::LEFT:
						mLeft = true;
						break;

					case KeyAction::RIGHT:
						mRight = true;
						break;

					case KeyAction::SELECT:
						mLastTextKey = "return";
						mSelect = true;
						break;
					case KeyAction::BACK:
						mExit = true;
						break;
					default:
						break;
				}
				break;
			}

			case SDL_WINDOWEVENT:
				switch (event.window.event)
				{
					case SDL_WINDOWEVENT_FOCUS_LOST:
						mWindowFocus = false;
						break;

					case SDL_WINDOWEVENT_FOCUS_GAINED:
						mWindowFocus = true;
						break;
				}
		}
	}
#ifdef BLOBBY_SWITCH2
    updateMenuNavigation();
#endif
}

#ifdef BLOBBY_SWITCH2
void InputManager::updateMenuNavigation()
{
    mControllers.update();
    int x = 0, y = 0;
    unsigned dpad = 0;
    for (int i = 0; i < 9; ++i)
    {
        if(!mControllers.connected(i)) continue;
        const auto& f=mControllers.frame(i);
        const auto& old=mControllers.previous(i);
        if(f.select && !old.select) { mSelect=true; mLastTextKey="return"; }
        if(f.back && !old.back) mMenuBack=true;
        if(f.pause && !old.pause) mExit=true;
        if(f.dpad && !dpad) dpad=f.dpad;
        if(x==0 && y==0 && (std::abs(f.x)>=8000 || std::abs(f.y)>=8000)) { x=f.x; y=f.y; }
    }
    using D = MenuNavigation::Direction;
    const D direction = mMenuNavigation.update(x, y, dpad, SDL_GetTicks(), mRepeatMenuSlider);
    if (direction != D::None)
    {
        mUp = direction == D::Up;
        mDown = direction == D::Down;
        mLeft = direction == D::Left;
        mRight = direction == D::Right;
    }
}
#endif

// GUI-Methods
bool InputManager::up() const
{
	return mUp;
}

bool InputManager::down() const
{
	return mDown;
}

bool InputManager::left() const
{
	return mLeft;
}

bool InputManager::right() const
{
	return mRight;
}

bool InputManager::select() const
{
	return mSelect;
}

bool InputManager::exit() const
{
	return mExit;
}

Vector2 InputManager::position() const
{
#ifdef BLOBBY_MODERN_UI
    if (mTouchPointer) return mApp->getRenderManager().normalizedToGame(mTouchPosition.x,mTouchPosition.y);
#endif
	int windowX = 0;
	int windowY = 0;

    int mouseX=0,mouseY=0;
	SDL_GetMouseState(&mouseX, &mouseY);

	SDL_GetWindowSize(mApp->getWindow(), &windowX, &windowY);
    if(windowX<=0 || windowY<=0) return Vector2(-10000,-10000);
    return mApp->getRenderManager().normalizedToGame(float(mouseX)/windowX,float(mouseY)/windowY);
}

bool InputManager::click() const
{
    if(!mClick) return false;
    const auto p=position();
    return p.x>=0 && p.x<800 && p.y>=0 && p.y<600;
}

bool InputManager::doubleClick() const
{
	return mDoubleClick;
}


bool InputManager::mouseWheelUp() const
{
	return mMouseWheelUp;
}

bool InputManager::mouseWheelDown() const
{
	return mMouseWheelDown;
}

bool InputManager::unclick() const
{
	return mUnclick;
}

bool InputManager::windowFocus() const
{
	return mWindowFocus;
}

bool InputManager::running() const
{
	return mRunning;
}

void InputManager::setEndBlobby()
{
	mRunning = false;
}

std::string InputManager::getLastTextKey()
{
	if (!mLastTextKey.empty())
	{
		return mLastTextKey;
	}
	else
		return "";
}

std::string InputManager::getLastActionKey() const
{
	return SDL_GetKeyName(mLastActionKey);
}

std::string InputManager::getLastJoyAction() const
{
	return mLastJoyAction;
}

void InputManager::captureMouse( bool c )
{
	mMouseCaptured = c;
}

bool InputManager::isMouseCaptured() const
{
	return mMouseCaptured;
}

SDL_Joystick* InputManager::getJoystickById(int joyId)
{
	return mJoystickPool->getJoystick(joyId);
}

void InputManager::setMouseMarker(int target)
{
	mApp->getRenderManager().setMouseMarker(target);
}

bool InputManager::isKeyPressed(SDL_Keycode code) const
{
	const Uint8* keyState = SDL_GetKeyboardState(nullptr);
	return keyState[SDL_GetScancodeFromKey(code)];
}

bool InputManager::isJoyActionActive(const JoystickAction& action) const
{
	SDL_Joystick* joystick = mJoystickPool->getJoystick(action.joyid);

	if (joystick != nullptr)
	{
		switch (action.type)
		{
			case JoystickAction::AXIS:
				if (action.number < 0)
				{
					return (SDL_JoystickGetAxis(joystick, -action.number - 1) < -15000);
				}
				else if (action.number > 0)
				{
					return (SDL_JoystickGetAxis(joystick, action.number - 1) > 15000);
				}
				break;

			case JoystickAction::BUTTON:
				return SDL_JoystickGetButton(joystick, action.number);
			default:
				break;
		}
	}
	return false;
}

