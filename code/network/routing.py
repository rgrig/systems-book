#!/usr/bin/env python3
"""How long does it take for a network to notice that a link failed?

In each round, each node tells its neighbours what it knows.
  distance vector: "I can reach t with cost d", for all t
  link state: "x has these links", for all news about x
We count the rounds until all nodes know the correct distances.
"""
from math import inf
from random import Random


def distances(nodes, cost):
    d = {(x, y): 0 if x == y else cost.get((x, y), inf) for x in nodes for y in nodes}
    for k in nodes:
        for x in nodes:
            for y in nodes:
                d[x, y] = min(d[x, y], d[x, k] + d[k, y])
    return d


def one_round(nodes, cost, d):
    return {(x, t): 0 if x == t else
            min((c + d[n, t] for (y, n), c in cost.items() if y == x), default=inf)
            for x in nodes for t in nodes}


def distance_vector(nodes, cost, d):
    goal, rounds = distances(nodes, cost), 0
    while d != goal:
        d, rounds = one_round(nodes, cost, d), rounds + 1
    return rounds


def link_state(nodes, cost, failed):
    """The two ends of the failed link broadcast; count rounds until everybody got both."""
    rounds = 0
    informed = {x: {x} for x in failed}
    while any(len(i) < len(nodes) for i in informed.values()):
        informed = {x: i | {n for (y, n) in cost if y in i} for x, i in informed.items()}
        rounds += 1
    return rounds


def without(cost, a, b):
    return {link: c for link, c in cost.items() if set(link) != {a, b}}


def both_ways(links):
    return {link: c for (x, y), c in links.items() for link in ((x, y), (y, x))}


def triangle():
    print('Triangle: A-B and B-C cost 1, A-C is a slow link; then, B-C fails')
    for slow in (10, 100, 1000):
        cost = both_ways({('A', 'B'): 1, ('B', 'C'): 1, ('A', 'C'): slow})
        after = without(cost, 'B', 'C')
        print(f'  cost of A-C {slow:4}:'
              f' distance vector {distance_vector("ABC", after, distances("ABC", cost)):4} rounds,'
              f' link state {link_state("ABC", after, "BC")} rounds')


def line():
    print('Line: A-B-C, with costs 1; then, B-C fails. Distances to C:')
    cost = both_ways({('A', 'B'): 1, ('B', 'C'): 1})
    d, after = distances('ABC', cost), without(cost, 'B', 'C')
    for k in range(7):
        print(f'  after {k} rounds: A {d["A", "C"]}, B {d["B", "C"]}')
        d = one_round('ABC', after, d)


def random_networks(count=200, size=20, extra=20):
    rng, dv, ls = Random(1), [], []
    nodes = range(size)
    while len(dv) < count:
        links = {(x, rng.randrange(x)): rng.randint(1, 10) for x in nodes if x > 0}
        for _ in range(extra):
            links[tuple(sorted(rng.sample(nodes, 2), reverse=True))] = rng.randint(1, 10)
        cost = both_ways(links)
        a, b = rng.choice(sorted(links))
        before, after = distances(nodes, cost), without(cost, a, b)
        if inf in distances(nodes, after).values():
            continue  # these would count for ever
        dv.append(distance_vector(nodes, after, before))
        ls.append(link_state(nodes, after, (a, b)))
    print(f'{count} random networks with {size} nodes; one link fails, but there is a detour')
    for name, r in ('distance vector', sorted(dv)), ('link state', sorted(ls)):
        print(f'  {name:15}: median {r[count // 2]}, maximum {r[-1]} rounds')


if __name__ == '__main__':
    triangle()
    line()
    random_networks()
