# Bomb and chain resolution

The original English manual explicitly says a bomb destroys balls in its radius. Earlier code removed up to two neighboring indices on the same track, even if those centers were far apart. This pass resolves normal runs before removing anything, evaluates the bomb against visible marble centers on both tracks, detonates additional marked bombs once each, then compacts all parallel chain arrays together. It also retains the clear-distance bonus if the meter fills on the exact frame the last chain is destroyed.

The 44-pixel radius, collateral score and chain-reaction multipliers remain provisional; the manual does not specify them. Hidden/tunnel balls are excluded from collateral damage to avoid deleting unseen marbles. Tests cover radius boundaries, hidden marbles, already-marked marbles and an adjacent track. The title and startup screen remain unchanged. Native hardware validation remains necessary.
