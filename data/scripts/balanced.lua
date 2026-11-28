-- Balanced: paced serves and readable, difficulty-dependent interceptions.
-- The bot API mirrors the court when this bot plays on the right.
local weakness = math.max(0, math.min(1, __DIFFICULTY))
local center = CONST_FIELD_MIDDLE
local home = 188
local minX = CONST_BLOBBY_BODY_RADIUS + 5
local maxX = center - CONST_NET_RADIUS - CONST_BLOBBY_BODY_RADIUS - 3
local readInterval = 2 + math.floor(weakness * 7)
local serveDelay = 15 + math.floor(weakness * 22)
local jumpLead = 28 - math.floor(weakness * 10)

local serveFrames = 0
local readFrames = 0
local target = home
local jumpIn = math.huge

local function clamp(x, low, high)
    return math.max(low, math.min(high, x))
end

local function resetRead()
    target = home
    jumpIn = math.huge
    readFrames = 0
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
    -- Alternate two predictable serves so a player can learn both.
    local offset = getScore() % 2 == 0 and 27 or 19
    if moveto(clamp(ballx() - offset, minX, maxX)) and serveFrames >= serveDelay then
        jump()
    end
end

local function readBall(x, vx)
    local highX, highVx, highTime = estimate_x_at_y(CONST_BLOBBY_MAX_JUMP - 25)
    if highTime < 90 and highX < center and x + vx * highTime < center then
        local forwardOffset = clamp(36 + math.min(0, highVx) * 3, 9, 36)
        local intercept = clamp(highX - forwardOffset, minX, maxX)
        local moveTime = math.abs(intercept - posx()) / CONST_BLOBBY_SPEED
        if highTime >= moveTime + 5 or moveTime < 6 then
            target = intercept
            jumpIn = highTime - jumpLead
            return
        end
    end

    local lowX, lowVx, lowTime = estimate_x_at_y(CONST_BALL_BLOBBY_HEAD)
    if lowTime < 100 and lowX < center then
        target = clamp(lowX - (lowVx < -6 and 5 or 15), minX, maxX)
        -- A short jump can still redirect a low ball near the net.
        jumpIn = x < center and lowX > 270 and lowTime - 10 or math.huge
    elseif x < center then
        target = clamp(x + vx * 5, minX, maxX)
        jumpIn = math.huge
    else
        target = home
        jumpIn = math.huge
    end
end

function OnGame()
    serveFrames = 0
    local x, _, vx = balldata()
    if x > center and (vx >= 0 or x > center + 150 - 135 * weakness) then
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

    if x < center and jumpIn <= 0 and math.abs(target - posx()) < 25 and not launched() then
        jump()
        jumpIn = math.huge
    else
        jumpIn = jumpIn - 1
    end
end
