"""Offline tuning for the tank heading Kalman filter.

Prompts for a CSV recorded by the client's recording panel
(columns: Seconds, left_v, right_v, imu_v, voltage) and for which test the
robot was doing (recordings A-E from the heading guide), then computes the
matching tuning numbers. Results are saved to kalman_params.json so later
recordings build on earlier ones (e.g. C needs b_A from A, D/E use them all).

Units in the CSV: velocities in m/s, imu_v in rad/s (raw, boot bias NOT removed).
All math is done in rad/s; plots are shown in deg/s.
"""

import json
import math
import os
import sys

import numpy as np

PARAMS_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "kalman_params.json")

# Placeholder values from the guide, used until a recording replaces them.
DEFAULT_PARAMS = {
    "R_GYRO": 1e-4,
    "R_DIFF_BASE": 1e-3,
    "K_ENC": 0.5,
    "Q_BIAS": 1e-6,
    "V_STOP": 0.01,
    "W_EFF": 0.35,
    "b_A": 0.0,
}

TUNABLE = ("R_GYRO", "R_DIFF_BASE", "K_ENC", "Q_BIAS", "V_STOP", "W_EFF")


# --------------------------------------------------------------------------- filter


def run_filter(t, vL, vR, w_gyro, R_GYRO, R_DIFF_BASE, K_ENC, Q_BIAS, V_STOP, W_EFF,
               b0=0.0, P0=1e-4):
    """Same filter as the C++ firmware version. Returns per-sample arrays
    (heading, bias, variance, innovation), each len(t) - 1."""
    b, P, theta = b0, P0, 0.0
    headings, biases, variances, innovations = [], [], [], []
    for i in range(1, len(t)):
        dt = t[i] - t[i - 1]
        # predict
        P += Q_BIAS * dt
        # measurement + trust
        w_enc = (vR[i] - vL[i]) / W_EFF
        stopped = abs(vL[i]) < V_STOP and abs(vR[i]) < V_STOP
        if stopped:
            z, R = w_gyro[i], R_GYRO
        else:
            z, R = w_gyro[i] - w_enc, R_DIFF_BASE + K_ENC * w_enc**2
        # update
        K = P / (P + R)
        innovations.append(z - b)
        b += K * (z - b)
        P *= 1 - K
        # heading (left unwrapped here so plots are continuous)
        theta += (w_gyro[i] - b) * dt
        headings.append(theta); biases.append(b); variances.append(P)
    return np.array(headings), np.array(biases), np.array(variances), np.array(innovations)


# --------------------------------------------------------------------------- io helpers


def load_csv(path):
    data = np.genfromtxt(path, delimiter=",", names=True)
    if data.size < 3:
        sys.exit(f"{path} has fewer than 3 rows; nothing to tune on.")
    required = ("Seconds", "left_v", "right_v", "imu_v")
    missing = [c for c in required if c not in data.dtype.names]
    if missing:
        sys.exit(f"{path} is missing columns: {', '.join(missing)}")
    order = np.argsort(data["Seconds"])
    data = data[order]
    t = data["Seconds"].astype(float)
    # Drop duplicate timestamps (dt = 0 breaks integration).
    keep = np.concatenate(([True], np.diff(t) > 0))
    t = t[keep]
    vL = data["left_v"][keep].astype(float)
    vR = data["right_v"][keep].astype(float)
    w_gyro = data["imu_v"][keep].astype(float)  # already rad/s
    return t, vL, vR, w_gyro


def load_params():
    params = dict(DEFAULT_PARAMS)
    if os.path.exists(PARAMS_PATH):
        with open(PARAMS_PATH) as f:
            params.update(json.load(f))
    return params


def save_params(params, updates):
    if not updates:
        return
    print("\nNew values:")
    for k, v in updates.items():
        old = params.get(k)
        print(f"  {k:12s} {fmt(old):>12s} -> {fmt(v)}")
    if ask("Save these to kalman_params.json? [Y/n]", "y").lower().startswith("y"):
        params.update(updates)
        with open(PARAMS_PATH, "w") as f:
            json.dump(params, f, indent=2)
        print(f"Saved to {PARAMS_PATH}")


def ask(prompt, default=None):
    suffix = f" ({default})" if default is not None and not prompt.endswith("]") else ""
    try:
        ans = input(f"{prompt}{suffix}: ").strip()
    except EOFError:
        ans = ""
    if not ans and default is not None:
        return str(default)
    return ans


def ask_float(prompt, default):
    while True:
        ans = ask(prompt, default)
        try:
            return float(ans)
        except ValueError:
            print("  Please enter a number.")


def fmt(v):
    if v is None:
        return "-"
    return f"{v:.4g}"


def moving_mask(vL, vR, v_stop):
    return (np.abs(vL) >= v_stop) | (np.abs(vR) >= v_stop)


def summary(t, vL, vR, params):
    dt = np.diff(t)
    moving = moving_mask(vL, vR, params["V_STOP"])
    print(f"\n{len(t)} samples over {t[-1] - t[0]:.1f} s "
          f"(median dt {np.median(dt) * 1000:.0f} ms, max dt {dt.max() * 1000:.0f} ms)")
    print(f"Moving in {moving.mean() * 100:.0f}% of samples (V_STOP = {params['V_STOP']:.3g} m/s)")


def try_plot():
    try:
        import matplotlib.pyplot as plt  # noqa: F401
        return plt
    except ImportError:
        print("(matplotlib not installed; skipping plots. `pip install matplotlib` to enable.)")
        return None


# --------------------------------------------------------------------------- recordings


def tune_A(t, vL, vR, w_gyro, params):
    """Sit still: R_GYRO, b_A, Q_BIAS, V_STOP."""
    moving = moving_mask(vL, vR, params["V_STOP"])
    if moving.any():
        print(f"Warning: encoders report motion in {moving.sum()} samples; using only the still ones.")
    still = ~moving
    w = w_gyro[still]
    ts = t[still]

    b_A = float(np.mean(w))
    R_GYRO = float(np.var(w - b_A))
    print(f"\nGyro bias b_A = {b_A:.5f} rad/s ({math.degrees(b_A):.4f} deg/s)")
    print(f"Gyro noise R_GYRO = {R_GYRO:.3g} (rad/s)^2  (std {math.sqrt(R_GYRO):.4f} rad/s)")

    # Q_BIAS: treat the bias as a random walk. Over a chunk of length T the bias
    # changes with variance Q*T, so Q ~ mean(diff of chunk means)^2 / T, after
    # removing the part of the difference that is just averaging noise.
    chunk = 10.0
    edges = np.arange(ts[0], ts[-1] + 1e-9, chunk)
    means, counts = [], []
    for lo in edges:
        sel = (ts >= lo) & (ts < lo + chunk)
        if sel.sum() >= 3:
            means.append(w[sel].mean()); counts.append(sel.sum())
    Q_BIAS = None
    if len(means) >= 3:
        means = np.array(means); counts = np.array(counts)
        d = np.diff(means)
        noise = R_GYRO * (1 / counts[:-1] + 1 / counts[1:])
        q = float(np.mean(np.maximum(d**2 - noise, 0)) / chunk)
        Q_BIAS = max(q, 1e-9)
        drift = (means[-1] - means[0]) / (ts[-1] - ts[0])
        print(f"Chunk means over {len(means)} x {chunk:.0f}s chunks: "
              f"spread {np.ptp(means):.2e} rad/s, net drift {drift:.2e} rad/s per s")
        print(f"Q_BIAS = {Q_BIAS:.3g} (rad/s)^2 per s")
    else:
        print(f"Recording too short for Q_BIAS (need >= {3 * chunk:.0f}s still); keeping {fmt(params['Q_BIAS'])}.")

    v_max = float(max(np.abs(vL).max(), np.abs(vR).max()))
    V_STOP = None
    if moving.mean() > 0.1:
        print(f"Robot moved in {moving.mean() * 100:.0f}% of samples, so this doesn't look like a still "
              f"recording. Not changing V_STOP; re-record A without touching the robot.")
    else:
        V_STOP = max(1.5 * v_max, 0.01)
        print(f"Largest encoder speed while still: {v_max:.4f} m/s -> V_STOP = {V_STOP:.3g} m/s")

    gyro_only_drift = np.degrees(np.sum(w_gyro[1:] * np.diff(t)))
    print(f"Heading drift with no bias correction: {gyro_only_drift:.1f} deg over {t[-1] - t[0]:.0f}s")

    updates = {"b_A": b_A, "R_GYRO": R_GYRO}
    if V_STOP is not None:
        updates["V_STOP"] = V_STOP
    if Q_BIAS is not None:
        updates["Q_BIAS"] = Q_BIAS

    plt = try_plot()
    if plt:
        fig, ax = plt.subplots(2, 1, sharex=True, figsize=(10, 6))
        ax[0].plot(t, np.degrees(w_gyro), lw=0.8, label="gyro")
        ax[0].axhline(math.degrees(b_A), color="r", label="b_A")
        ax[0].set_ylabel("deg/s"); ax[0].legend()
        p = {**params, **updates}
        _, b, P, _ = run_filter(t, vL, vR, w_gyro, *[p[k] for k in TUNABLE], b0=0.0)
        ax[1].plot(t[1:], np.degrees(b), label="filter bias (from b0=0)")
        ax[1].axhline(math.degrees(b_A), color="r", ls="--", label="b_A")
        ax[1].set_ylabel("deg/s"); ax[1].set_xlabel("s"); ax[1].legend()
        fig.suptitle("Recording A: sitting still")
        plt.show()
    return updates


def tune_B(t, vL, vR, w_gyro, params):
    """Drive straight: R_DIFF_BASE."""
    moving = moving_mask(vL, vR, params["V_STOP"])
    if moving.sum() < 5:
        sys.exit("Fewer than 5 moving samples; is this really a driving recording?")
    w_enc = (vR - vL) / params["W_EFF"]
    diff = (w_gyro - w_enc)[moving]
    R_DIFF_BASE = float(np.var(diff))
    print(f"\nmean(w_gyro - w_enc) while moving = {diff.mean():.5f} rad/s "
          f"(b_A = {params['b_A']:.5f}; these should be close)")
    if abs(diff.mean() - params["b_A"]) > 3 * math.sqrt(R_DIFF_BASE / moving.sum()) + 0.01:
        print("  Noticeably different from b_A: check gyro/encoder signs and W_EFF (guide Part 6).")
    print(f"R_DIFF_BASE = var(w_gyro - w_enc) = {R_DIFF_BASE:.3g} (rad/s)^2")
    print(f"Mean |w_enc| while moving: {np.abs(w_enc[moving]).mean():.3f} rad/s "
          "(should be small for straight driving)")

    plt = try_plot()
    if plt:
        fig, ax = plt.subplots(2, 1, sharex=True, figsize=(10, 6))
        ax[0].plot(t, vL, label="vL"); ax[0].plot(t, vR, label="vR")
        ax[0].set_ylabel("m/s"); ax[0].legend()
        ax[1].plot(t, np.degrees(w_gyro), lw=0.8, label="gyro")
        ax[1].plot(t, np.degrees(w_enc), lw=0.8, label="encoders")
        ax[1].set_ylabel("deg/s"); ax[1].set_xlabel("s"); ax[1].legend()
        fig.suptitle("Recording B: driving straight")
        plt.show()
    return {"R_DIFF_BASE": R_DIFF_BASE}


def tune_C(t, vL, vR, w_gyro, params):
    """Spin in place: W_EFF and K_ENC."""
    turns = ask_float("How many full turns did the robot make in this recording?", 30)
    dt = np.diff(t)
    enc_dist = float(np.sum((vR[1:] - vL[1:]) * dt))  # integral of (vR - vL) dt, metres
    W_EFF = abs(enc_dist) / (turns * 2 * math.pi)
    gyro_angle = float(np.sum((w_gyro[1:] - params["b_A"]) * dt))
    print(f"\nIntegral of (vR - vL) dt = {enc_dist:.3f} m  ->  W_EFF = {W_EFF:.4f} m")
    print(f"Gyro (minus b_A) says {math.degrees(gyro_angle) / 360:.2f} turns; you said {turns:g}.")
    if np.sign(enc_dist) != np.sign(gyro_angle):
        print("  WARNING: gyro and encoders disagree on spin direction. Fix signs first (guide Part 6).")
    elif abs(abs(gyro_angle) / (turns * 2 * math.pi) - 1) > 0.1:
        print("  Gyro is >10% off your turn count: check the gyro range/scale or the count.")

    # K_ENC: bin moving samples by |w_enc| and regress mean squared residual
    # (w_gyro - w_enc - b_A)^2 against w_enc^2. Slope = K_ENC.
    moving = moving_mask(vL, vR, params["V_STOP"])
    w_enc = (vR - vL) / W_EFF
    resid2 = ((w_gyro - w_enc - params["b_A"]) ** 2)[moving]
    x = (w_enc ** 2)[moving]
    updates = {"W_EFF": W_EFF}
    if moving.sum() >= 10:
        n_bins = int(min(8, moving.sum() // 5))
        edges = np.quantile(x, np.linspace(0, 1, n_bins + 1))
        bx, by = [], []
        for lo, hi in zip(edges[:-1], edges[1:]):
            sel = (x >= lo) & (x <= hi)
            if sel.sum():
                bx.append(x[sel].mean()); by.append(resid2[sel].mean())
        bx, by = np.array(bx), np.array(by)
        if np.ptp(bx) > 0:
            slope, intercept = np.polyfit(bx, by, 1)
            K_ENC = float(max(slope, 0.0))
            print(f"Fit of mean (w_gyro - w_enc - b_A)^2 vs w_enc^2 over {len(bx)} speed bins:")
            print(f"  slope K_ENC = {K_ENC:.3g}, intercept = {intercept:.3g} "
                  f"(compare R_DIFF_BASE = {params['R_DIFF_BASE']:.3g})")
            if slope <= 0:
                print("  Slope <= 0: spin speeds may be too similar. Record slow, medium and fast spins.")
            updates["K_ENC"] = K_ENC
            plt = try_plot()
            if plt:
                fig, ax = plt.subplots(figsize=(7, 5))
                ax.scatter(x, resid2, s=4, alpha=0.3, label="samples")
                ax.scatter(bx, by, color="r", label="bin means")
                xs = np.linspace(0, bx.max(), 50)
                ax.plot(xs, intercept + slope * xs, "k--", label=f"fit, slope {slope:.3g}")
                ax.set_xlabel("w_enc^2  (rad/s)^2"); ax.set_ylabel("(w_gyro - w_enc - b_A)^2")
                ax.legend(); ax.set_title("Recording C: encoder slip vs. turn rate")
                plt.show()
        else:
            print("All spins at one speed; can't fit K_ENC. Record slow, medium and fast spins.")
    else:
        print("Too few moving samples to fit K_ENC.")
    return updates


def evaluate(t, vL, vR, w_gyro, params):
    """Heading traces for fused, gyro-with-b_A and encoder-only, plus filter internals."""
    dt = np.diff(t)
    theta, b, P, innov = run_filter(t, vL, vR, w_gyro, *[params[k] for k in TUNABLE],
                                    b0=params["b_A"])
    gyro_only = np.cumsum((w_gyro[1:] - params["b_A"]) * dt)
    enc_only = np.cumsum(((vR[1:] - vL[1:]) / params["W_EFF"]) * dt)
    return theta, b, P, innov, gyro_only, enc_only


def wrap(a):
    return (a + math.pi) % (2 * math.pi) - math.pi


def tune_DE(t, vL, vR, w_gyro, params, label):
    """Final test: compare estimators and optionally grid-search the noise knobs."""
    true_final = math.radians(ask_float(
        "True final heading relative to the start, in degrees (0 if it returned to the mark facing the same way)", 0))
    theta, b, P, innov, gyro_only, enc_only = evaluate(t, vL, vR, w_gyro, params)

    print("\nFinal heading error:")
    for name, est in (("fused", theta), ("gyro - b_A", gyro_only), ("encoders only", enc_only)):
        print(f"  {name:14s} {math.degrees(wrap(est[-1] - true_final)):8.2f} deg")
    moving = moving_mask(vL, vR, params["V_STOP"])[1:]
    if moving.any():
        print(f"Mean innovation while moving: {innov[moving].mean():.2e} rad/s "
              "(should be ~0; a consistent offset means a sign/unit/W_EFF problem)")
    print(f"Bias estimate: start {b[0]:.5f}, end {b[-1]:.5f}, range {np.ptp(b):.2e} rad/s")

    updates = {}
    if ask("Grid-search R_DIFF_BASE, K_ENC, Q_BIAS to minimise final error? [y/N]", "n").lower().startswith("y"):
        best = None
        base = {k: params[k] for k in ("R_DIFF_BASE", "K_ENC", "Q_BIAS")}
        scales = np.logspace(-2, 2, 9)
        for sr in scales:
            for sk in scales:
                for sq in scales:
                    p = {**params, "R_DIFF_BASE": base["R_DIFF_BASE"] * sr,
                         "K_ENC": base["K_ENC"] * sk, "Q_BIAS": base["Q_BIAS"] * sq}
                    th, *_ = run_filter(t, vL, vR, w_gyro, *[p[k] for k in TUNABLE], b0=p["b_A"])
                    err = abs(wrap(th[-1] - true_final))
                    if best is None or err < best[0]:
                        best = (err, {k: p[k] for k in base})
        print(f"\nBest final error {math.degrees(best[0]):.2f} deg with:")
        for k, v in best[1].items():
            edge = "  <- edge of search range, re-run to search further" if (
                np.isclose(v, base[k] * scales[0]) or np.isclose(v, base[k] * scales[-1])) else ""
            print(f"  {k:12s} {fmt(v)}  (was {fmt(base[k])}){edge}")
        print("Note: tuned on one recording, so it can overfit. Check it on the other test (D vs E) too.")
        updates = best[1]
        theta, b, P, innov, gyro_only, enc_only = evaluate(t, vL, vR, w_gyro, {**params, **updates})

    plt = try_plot()
    if plt:
        tt = t[1:]
        fig, ax = plt.subplots(4, 1, sharex=True, figsize=(10, 9))
        ax[0].plot(tt, np.degrees(theta), label="fused")
        ax[0].plot(tt, np.degrees(gyro_only), label="gyro - b_A")
        ax[0].plot(tt, np.degrees(enc_only), label="encoders only")
        ax[0].axhline(math.degrees(true_final), color="k", ls=":", label="true final")
        ax[0].set_ylabel("heading (deg)"); ax[0].legend()
        ax[1].plot(tt, np.degrees(b)); ax[1].set_ylabel("bias (deg/s)")
        ax[2].semilogy(tt, P); ax[2].set_ylabel("P")
        ax[3].plot(tt, np.degrees(innov), lw=0.6); ax[3].axhline(0, color="k", lw=0.5)
        ax[3].set_ylabel("innovation (deg/s)"); ax[3].set_xlabel("s")
        fig.suptitle(f"Recording {label}: final test")
        plt.show()
    return updates


RECORDINGS = {
    "A": ("Sat perfectly still", tune_A),
    "B": ("Drove straight back and forth", tune_B),
    "C": ("Spun in place (slow, medium, fast)", tune_C),
    "D": ("Drove a square back to a tape mark", lambda *a: tune_DE(*a, "D")),
    "E": ("Mixed driving back to a tape mark", lambda *a: tune_DE(*a, "E")),
}


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else ask("Path to CSV", "client/output.csv")
    path = os.path.expanduser(path.strip().strip("'\""))
    if not os.path.isfile(path):
        sys.exit(f"No such file: {path}")

    print("\nWhat was the robot doing?")
    for key, (desc, _) in RECORDINGS.items():
        print(f"  {key}) {desc}")
    while True:
        choice = ask("Choice [A-E]").upper()
        if choice in RECORDINGS:
            break
        print("  Enter A, B, C, D or E.")

    params = load_params()
    print("\nCurrent parameters: " + ", ".join(f"{k}={fmt(params[k])}" for k in (*TUNABLE, "b_A")))
    if choice in "BC" and not os.path.exists(PARAMS_PATH):
        print("Note: no saved results yet; run recording A first for a real b_A and V_STOP.")

    t, vL, vR, w_gyro = load_csv(path)
    summary(t, vL, vR, params)
    updates = RECORDINGS[choice][1](t, vL, vR, w_gyro, params)
    save_params(params, updates)

    print("\nC++ constants:")
    final = {**params, **(updates or {})}
    for k in TUNABLE:
        print(f"const float {k:<11s} = {final[k]:.6g};")


if __name__ == "__main__":
    main()
