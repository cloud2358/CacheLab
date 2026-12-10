/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

enum { MAX_SET_BITS = 9, MAX_WAYS = 16, POLICY_TRIALS = 32 };

static void fill_probes(int count, uint32_t stride)
{
    for (int i = 0; i < count; i++)
        cache_load((uint32_t)i * stride);
}

static int first_missed_probe(int count, uint32_t stride)
{
    for (int i = 0; i < count; i++) {
        if (!cache_load((uint32_t)i * stride))
            return i;
    }
    return count;
}

static int detect_policy(int E, uint32_t stride)
{
    if (E == 1)
        return POLICY_LRU;

    int victim = -1;
    for (int trial = 0; trial < POLICY_TRIALS; trial++) {
        cache_flush();
        fill_probes(E, stride);
        cache_load(0);                    /* Refresh A0 for LRU. */
        cache_load((uint32_t)E * stride); /* Evict one of the original blocks. */

        /* The first miss reveals the victim before further probes can evict. */
        int current = first_missed_probe(E, stride);
        if (current > 1 || (victim != -1 && current != victim))
            return POLICY_RANDOM;
        victim = current;
    }

    return victim == 0 ? POLICY_FIFO : POLICY_LRU;
}

void solve(void)
{
    int b = 0;

    /* Load block 0. The first power-of-two offset that misses is its size. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    uint32_t stride = UINT32_C(1) << (b + MAX_SET_BITS);
    int E;
    for (E = 1; E <= MAX_WAYS; E++) {
        cache_flush();
        fill_probes(E + 1, stride);
        if (first_missed_probe(E + 1, stride) < E + 1)
            break;
    }

    /* Leave stride itself available as the candidate for s == MAX_SET_BITS. */
    uint32_t probe_stride = 2 * stride;
    int s;
    for (s = 1; s <= MAX_SET_BITS; s++) {
        cache_flush();
        fill_probes(E, probe_stride);
        cache_load(UINT32_C(1) << (b + s));
        if (first_missed_probe(E, probe_stride) < E)
            break;
    }

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);

    int policy = detect_policy(E, stride);
    report(b, s, E, policy, write_allocate);
}
