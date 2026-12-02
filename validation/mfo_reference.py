""" Independent reference implementation of MFO in Python """
import argparse

import numpy as np

FUNCS = {
    "sphere": (lambda x: np.sum(x**2, axis=-1), -100, 100),
    "rosenbrock": (
        lambda x: np.sum(100 * (x[..., 1:] - x[..., :-1] ** 2) ** 2
                         + (x[..., :-1] - 1) ** 2, axis=-1), -30, 30),
    "schwefel": (lambda x: np.sum(-x * np.sin(np.sqrt(np.abs(x))), axis=-1),
                 -500, 500),
    "rastrigin": (
        lambda x: np.sum(x**2 - 10 * np.cos(2 * np.pi * x) + 10, axis=-1),
        -5.12, 5.12),
    "ackley": (
        lambda x: -20 * np.exp(-0.2 * np.sqrt(np.mean(x**2, axis=-1)))
        - np.exp(np.mean(np.cos(2 * np.pi * x), axis=-1)) + 20 + np.e,
        -32, 32),
    "griewank": (
        lambda x: np.sum(x**2, axis=-1) / 4000
        - np.prod(np.cos(x / np.sqrt(np.arange(1, x.shape[-1] + 1))), axis=-1)
        + 1, -600, 600),
}


def mfo(f, lb, ub, n, d, T, b=1.0, rng=None, lag=True):
    rng = rng or np.random.default_rng()
    M = rng.random((n, d)) * (ub - lb) + lb
    prev_pop = prev_fit = None
    F = OF = None
    curve = np.empty(T)
    for it in range(1, T + 1):
        flame_no = round(n - it * ((n - 1) / T))
        M = np.clip(M, lb, ub)
        OM = f(M)
        if it == 1:
            order = np.argsort(OM, kind="stable")
            F, OF = M[order].copy(), OM[order].copy()
        else:
            # MATLAB: [previous_population; best_flames]
            pop = prev_pop if lag else M
            fit = prev_fit if lag else OM
            dp = np.vstack([pop, F])
            df = np.concatenate([fit, OF])
            order = np.argsort(df, kind="stable")[:n]
            F, OF = dp[order].copy(), df[order].copy()
        curve[it - 1] = OF[0]
        prev_pop, prev_fit = M.copy(), OM.copy()

        a = -1 + it * (-1 / T)
        j = np.minimum(np.arange(n), flame_no - 1)  # flame of each moth
        Fj = F[j]
        dist = np.abs(Fj - M)
        t = (a - 1) * rng.random((n, d)) + 1
        M = dist * np.exp(b * t) * np.cos(2 * np.pi * t) + Fj
    return OF[0], F[0], curve


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-f", default="sphere", choices=FUNCS)
    ap.add_argument("-n", type=int, default=30)
    ap.add_argument("-d", type=int, default=30)
    ap.add_argument("-T", type=int, default=1000)
    ap.add_argument("--runs", type=int, default=10)
    ap.add_argument("--no-lag", action="store_true")
    args = ap.parse_args()

    f, lb, ub = FUNCS[args.f]
    best = [mfo(f, lb, ub, args.n, args.d, args.T,
                rng=np.random.default_rng(s), lag=not args.no_lag)[0]
            for s in range(args.runs)]
    print(f"{args.f}: mean={np.mean(best):.6g} std={np.std(best):.6g} "
          f"min={np.min(best):.6g} max={np.max(best):.6g}")


if __name__ == "__main__":
    main()
