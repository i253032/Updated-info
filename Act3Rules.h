#pragma once

// Single source of truth for Act 3 heat, mistake, failure and star rules.
// Act 3 (MST levels) never uses the route-heat formula and never adds MST
// edge weights to heat: Heat = Mistakes * MISTAKE_HEAT, nothing else.
namespace Act3Rules
{
    const int MISTAKE_HEAT = 3;
    const int MAX_ACT3_MISTAKES = 3;
    const int HEAT_BUDGET = 9;

    inline int heatFor(int mistakes)
    {
        return mistakes * MISTAKE_HEAT;
    }

    inline bool isFailed(int mistakes, int heat)
    {
        return mistakes >= MAX_ACT3_MISTAKES || heat > HEAT_BUDGET;
    }

    // finished + verified by the independent verifier + still inside budget.
    inline bool isPassed(bool finished, bool verified, int mistakes, int heat)
    {
        return finished && verified && mistakes < MAX_ACT3_MISTAKES && heat <= HEAT_BUDGET;
    }

    // Call only with the pass result. Failed missions always earn 0 stars.
    inline int starsFor(bool passed, int mistakes)
    {
        if (!passed) return 0;
        if (mistakes <= 0) return 3;
        if (mistakes == 1) return 2;
        if (mistakes == 2) return 1;
        return 0;
    }

    inline const char* failReason(int mistakes, int heat)
    {
        if (mistakes >= MAX_ACT3_MISTAKES) return "3 MISTAKES";
        if (heat > HEAT_BUDGET) return "HEAT EXCEEDED";
        return "INVALID RESULT";
    }
}
