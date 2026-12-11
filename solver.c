/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

/* Distinct blocks, all hit on the second pass exactly when none were evicted. */
static int all_resident(uint32_t stride, int count)
{
    cache_flush();
    for (int i = 0; i < count; ++i)
        cache_load((uint32_t)i * stride);
    for (int i = 0; i < count; ++i)
        if (!cache_load((uint32_t)i * stride))
            return 0;
    return 1;
}

static int infer_policy(uint32_t stride, int E)
{
    if (E == 1)
        return POLICY_LRU;

    int fifo_possible = 1;
    int lru_possible = 1;
    for (int trial = 0; trial < 192 && (fifo_possible || lru_possible); ++trial) {
        cache_flush();
        for (int i = 0; i < E; ++i)
            cache_load((uint32_t)i * stride);
        cache_load(0);
        cache_load((uint32_t)E * stride);

        /* Probe only one original line, so a probe miss cannot skew a
         * subsequent observation. FIFO evicts 0 and LRU evicts 1. */
        int probe = trial % 2;
        int hit = cache_load((uint32_t)probe * stride);
        fifo_possible &= hit == (probe != 0);
        lru_possible &= hit == (probe != 1);
    }
    if (fifo_possible)
        return POLICY_FIFO;
    if (lru_possible)
        return POLICY_LRU;
    return POLICY_RANDOM;
}

void solve(void)
{
    int b = 0;

    /* Load block 0. The first power-of-two offset that misses is its size. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* The largest possible set stride maps every probe to set 0. */
    uint32_t max_stride = UINT32_C(1) << (b + 9);
    int E = 1;
    while (all_resident(max_stride, E + 1))
        ++E;

    /* Below the true set stride E+1 blocks split among at least two sets. */
    int s = 1;
    while (all_resident(UINT32_C(1) << (b + s), E + 1))
        ++s;

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);
    int policy = infer_policy(UINT32_C(1) << (b + s), E);
    report(b, s, E, policy, write_allocate);
}
