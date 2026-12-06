#pragma once

// Single source of truth for Act 2 heat, mistake, failure and star rules.
namespace Act2Rules
{
    const int MAX_MISTAKES = 3;
    const int MISTAKE_HEAT = 3;
    // Used when no non-negative route cost exists (Level 2.2, or unreachable target).
    const int PENALTY_ONLY_BUDGET = MAX_MISTAKES * MISTAKE_HEAT;

    // ceil(1.5 * referenceCost) + 2
    inline int routeBudget(int referenceCost)
    {
        return (3 * referenceCost + 1) / 2 + 2;
    }

    inline bool isFailed(int mistakes, int heat, int budget)
    {
        return mistakes >= MAX_MISTAKES || heat > budget;
    }

    // Call only for a valid, completed, non-failed mission.
    // Level 2.1 has no RUN star cap (only Level 2.2 caps at 1 star when RUN is used).
    inline int routeStars(int cost, int referenceCost, int mistakes)
    {
        if (mistakes == 0 && cost <= referenceCost) return 3;
        if (mistakes <= 1 && 4LL * cost <= 5LL * referenceCost) return 2;
        return 1;
    }

    inline int penaltyStars(int mistakes, bool autoRun)
    {
        if (autoRun) return 1;
        if (mistakes == 0) return 3;
        return mistakes == 1 ? 2 : 1;
    }
}
