/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

static int g_b, g_s, g_E;

static uint32_t blkaddr(int i) { return (uint32_t)((uint64_t)i << g_b); }
static uint32_t setaddr(int tag, int sc) { return (uint32_t)((uint64_t)tag << (g_b + sc)); }

static int alive(int n, int d)
{
    int i, hits = 0;
    cache_flush();
    for (i = 0; i < n; i++)
        cache_load(blkaddr(i * d));
    {
        int chk = n < 4 ? n : 4;
        for (i = 0; i < chk; i++)
            hits += cache_load(blkaddr(i * d));
        return hits >= chk - 1;
    }
}

static int all_alive(int n, int sc)
{
    int i, ok = 1;
    cache_flush();
    for (i = 0; i < n; i++) cache_load(setaddr(i, sc));
    for (i = 0; i < n; i++) if (!cache_load(setaddr(i, sc))) ok = 0;
    return ok;
}

static int any_dead(int n, int sc)
{
    int i, dead = 0;
    cache_flush();
    for (i = 0; i < n; i++) cache_load(setaddr(i, sc));
    for (i = 0; i < n; i++) if (!cache_load(setaddr(i, sc))) dead = 1;
    return dead;
}

static int cap_at(int d, int hi)
{
    int lo = 1;
    while (lo + 1 < hi) {
        int mid = (lo + hi) / 2;
        int ok = alive(mid, d) + alive(mid, d) + alive(mid, d);
        if (ok >= 2) lo = mid; else hi = mid;
    }
    return lo;
}

static int probe_policy(void)
{
    int i, j, hits = 0;
    const int trials = 24;

    if (g_E <= 1) return POLICY_LRU;
    for (i = 0; i < trials; i++) {
        cache_flush();
        for (j = 0; j < g_E; j++)
            cache_load(setaddr(j, g_s));
        cache_load(0);
        cache_load(setaddr(g_E, g_s));
        if (cache_load(0)) hits++;
    }
    if (hits == trials) return POLICY_LRU;
    if (hits == 0) return POLICY_FIFO;
    return POLICY_RANDOM;
}

static int probe_write_allocate(void)
{
    cache_flush();
    cache_store(0);
    return cache_load(0);
}

void solve(void)
{
    int cap[12], j, s, E, policy, wa;

    g_s = 1; g_E = 1; g_b = 0;

    cache_flush();
    cache_load(0);
    while (g_b < 31 && cache_load((uint32_t)1 << g_b))
        g_b++;

    cap[0] = cap_at(1, 8193);
    for (j = 1; j <= 11; j++) {
        cap[j] = cap_at(1 << j, cap[j - 1] + 1);
        if (cap[j] == cap[j - 1])
            break;
    }
    s = j - 1;
    E = cap[j];

    if (s < 1) s = 1;
    if (s > 9) s = 9;
    {
        static const int k_Es[9] = {1, 2, 3, 4, 5, 6, 8, 12, 16};
        int i;
        for (i = 0; i < 9; i++) {
            int Ec = k_Es[i];
            if (all_alive(Ec, s) && any_dead(Ec + 1, s)) { E = Ec; break; }
        }
    }
    if (E < 1) E = 1;
    if (E > 16) E = 16;
    g_s = s; g_E = E;

    policy = probe_policy();
    wa = probe_write_allocate();
    report(g_b, g_s, g_E, policy, wa);
}
