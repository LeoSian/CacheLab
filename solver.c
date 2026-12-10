/*
 * solver.c - Infer the cache parameters for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

/* If a block was evicted, its first subsequent read exposes a miss. */
static int all_fit(int count, uint32_t stride)
{
    cache_flush();
    for (int i = 0; i < count; ++i)
        cache_load(i * stride);
    for (int i = 0; i < count; ++i)
        if (!cache_load(i * stride))
            return 0;
    return 1;
}

static int replacement_policy(int ways, uint32_t stride)
{
    int previous = -1;
    for (int trial = 0; trial < 96; ++trial) {
        cache_flush();
        for (int i = 0; i < ways; ++i)
            cache_load(i * stride);
        cache_load(0);               /* 0 is oldest in FIFO, 1 in LRU. */
        cache_load(ways * stride);
        int observed;
        if (!cache_load(0))
            observed = POLICY_FIFO;
        else if (!cache_load(stride))
            observed = POLICY_LRU;
        else
            return POLICY_RANDOM;    /* Neither deterministic victim was evicted. */
        if (trial && observed != previous)
            return POLICY_RANDOM;
        previous = observed;
    }
    return previous;
}

void solve(void)
{
    int b = 0;

    /* Load block 0. The first power-of-two offset that misses is its size. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* At most 512 sets, so this stride always maps back to set zero. */
    uint32_t stride = 1u << (b + 9);
    int ways = 1;
    while (all_fit(ways + 1, stride))
        ++ways;

    /* With smaller strides the ways+1 blocks spread across at least two sets. */
    int s = 0;
    while (all_fit(ways + 1, 1u << (b + s)))
        ++s;

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);
    int policy = ways == 1 ? POLICY_LRU : replacement_policy(ways, stride);
    report(b, s, ways, policy, write_allocate);
}
