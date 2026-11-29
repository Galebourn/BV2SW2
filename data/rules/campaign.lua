__AUTHOR__ = "Blobby Volley 2 Developers"
__TITLE__ = "Campaign"

SCORE_TO_WIN = 5

function IsWinning(left, right)
    return math.max(left, right) >= SCORE_TO_WIN and math.abs(left - right) >= 2
end
