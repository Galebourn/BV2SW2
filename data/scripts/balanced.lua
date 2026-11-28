-- Balanced: a read-and-react opponent for local play.
-- The bot API mirrors the court when this bot plays on the right.
local weakness = math.max(0, math.min(1, __DIFFICULTY))
local center = CONST_FIELD_MIDDLE
local home = 194
local minX = CONST_BLOBBY_BODY_RADIUS + 9
local maxX = center - CONST_NET_RADIUS - CONST_BLOBBY_BODY_RADIUS - 7
local readInterval = 4 + math.floor(weakness * 8)
local serveDelay = 17 + math.floor(weakness * 22)

local serveFrames = 0
local readFrames = 0
local target = home
local crouch = false

local function clamp(x, low, high)
    return math.max(low, math.min(high, x))
end

local function resetRead()
    target = home
    crouch = false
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
    -- A repeatable, moderate serve angled forward from just behind the ball.
    if moveto(clamp(ballx() - 14, minX, maxX)) and serveFrames >= serveDelay then
        jump()
    end
end

function OnGame()
    serveFrames = 0
    local x, y, vx, vy = balldata()
    if x > center and (vx >= 0 or x > center + 65 - 55 * weakness) then
        resetRead()
        moveto(home)
        return
    end

    if readFrames <= 0 then
        -- Prefer a ground return. Plan a single jump only for a nearby,
        -- descending ball that can be reached comfortably.
        local landing, _, time = estimate_x_at_y(CONST_BALL_BLOBBY_HEAD)
        target = home
        if time < 80 and landing < center then
            local offset = vx < -8 and 3 or 12
            target = clamp(landing - offset, minX, maxX)
        elseif x < center then
            target = clamp(x + vx * 7 - 9, minX, maxX)
        end
        readFrames = readInterval
    end
    readFrames = readFrames - 1
    moveto(target)

    local lead = 13 - math.floor(weakness * 6)
    local reach = 29 - weakness * 8
    local projected = x + vx * lead
    -- Require leaving this window before requesting another jump.
    local inWindow = x < center and projected < center and vy < -1 and
        y > CONST_BALL_BLOBBY_HEAD + 35 and y < CONST_BALL_BLOBBY_HEAD + 108 and
        math.abs(projected - posx()) <= reach and math.abs(target - posx()) < 27
    if inWindow and not crouch and not launched() then
        jump()
        crouch = true
    elseif not inWindow then
        crouch = false
    end
end
