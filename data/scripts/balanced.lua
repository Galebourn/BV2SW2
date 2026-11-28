-- Balanced: predictable serves and a measured defense based on descending
-- interception points. The bot API mirrors the court for right-side players.
local weakness = math.max(0, math.min(1, __DIFFICULTY))
local center = CONST_FIELD_MIDDLE
local home = 172
local minX = CONST_BLOBBY_BODY_RADIUS + 5
local maxX = center - CONST_NET_RADIUS - CONST_BLOBBY_BODY_RADIUS - 3
local serveDelay = 12 + math.floor(weakness * 24)
local readInterval = 1 + math.floor(weakness * 5)
local jumpLead = 29 - math.floor(weakness * 9)

local serveFrames = 0
local readFrames = 0
local target = home
local jumpIn = math.huge
local attack = false

local function clamp(x, low, high)
    return math.max(low, math.min(high, x))
end

local function resetRead()
    target = home
    jumpIn = math.huge
    readFrames = 0
    attack = false
end

function OnOpponentServe()
    serveFrames = 0
    resetRead()
    moveto(home)
end

function OnServe(ballReady)
    resetRead()
    if not ballReady then
        serveFrames = 0
        return
    end
    serveFrames = serveFrames + 1
    -- Serve from underneath for a high, readable first ball.
    local offset = getScore() % 2 == 0 and 2 or 5
    if moveto(clamp(ballx() + offset, minX, maxX)) and serveFrames >= serveDelay then
        jump()
    end
end

local function readBall(x, vx)
    local highX, highVx, highTime = estimate_x_at_y(CONST_BLOBBY_MAX_JUMP - 25)
    if highTime < 110 and highX < center and x + vx * highTime < center then
        local offset = highVx < 0 and 49 + highVx * 4 or 49
        local intercept = clamp(highX - clamp(offset, 11, 50), minX, maxX)
        local moveTime = math.abs(intercept - posx()) / CONST_BLOBBY_SPEED
        if attack or highTime > moveTime + 18 or moveTime < 4 then
            target = intercept
            jumpIn = highTime - jumpLead
            attack = highTime <= 32
            return
        end
    end
    attack = false

    local lowX, _, lowTime = estimate_x_at_y(CONST_BALL_BLOBBY_HEAD)
    if lowTime < 105 and lowX < center then
        target = clamp(lowX - (vx < -8 and 0 or 7), minX, maxX)
        jumpIn = lowTime - (lowX > 260 and 15 or 9)
    elseif x < center then
        target = clamp(x + vx * 5 - 7, minX, maxX)
        jumpIn = math.huge
    else
        target = home
        jumpIn = math.huge
    end
end

function OnBounce()
    readFrames = 0
end

function OnGame()
    serveFrames = 0
    local x, _, vx = balldata()
    if x > center and (vx >= 0 or x > center + 180 - 145 * weakness) then
        resetRead()
        moveto(home)
        return
    end
    if readFrames <= 0 then
        readBall(x, vx)
        readFrames = readInterval
    end
    readFrames = readFrames - 1
    moveto(target)

    if jumpIn <= 0 and math.abs(target - posx()) < 34 and not launched() then
        jump()
        jumpIn = math.huge
    else
        jumpIn = jumpIn - 1
    end
end
