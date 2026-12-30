"""Bori's running lifeline. Local +Z follows the paid-out rope, in metres."""

import numpy as np
from geometry import TAU, Model


def rescue():
    m = Model("Rescue")
    for i in range(12):
        m.group = f"Rope{i}"
        m.tube([[0, 0, -0.006], [0, 0, 1.006]], 0.036, "Hemp", "d5ad70", 10)
        if i % 2:
            # A stopper knot between handholds, with a red whipping.
            t = np.linspace(0, 2.75 * TAU, 46)
            path = np.stack([0.046 * np.cos(t), 0.046 * np.sin(t), 0.52 + t * 0.016], -1)
            m.tube(path, 0.022, "Hemp", "ddb780", 7, True)
            m.rod([0, 0, 0.39], [0, 0, 0.49], 0.04, "Cord", "a02f1e", 12)
    m.group = "RescueLoop"
    # A hand-sized becket, a bright cork float and brass eye at the free end.
    t = np.linspace(0, TAU, 41)
    path = np.stack([0.175 * np.sin(t), t * 0, 0.20 * (np.cos(t) - 1)], -1)
    m.tube(path, 0.031, "Hemp", "e6bc81", 10)
    m.rod([-0.147, 0, -0.316], [0.147, 0, -0.316], 0.062, "Oak", "d57728", 14)
    for side in (-1, 1):
        m.rod([0.091 * side, 0, -0.316], [0.125 * side, 0, -0.316], 0.064, "Cord", "fff4d1", 14)
    m.rod([0, 0, -0.046], [0, 0, 0.071], 0.061, "Bronze", "e2a455", 12)
    m.group = "TieOff"
    m.rod([0, 0, -0.79], [0, 0, 0.028], 0.044, "Oak", "876134", 10)
    m.rod([-0.19, 0, -0.07], [0.19, 0, -0.07], 0.04, "Bronze", "aa793d", 10)
    m.tube([[0, -0.04, 0.02], [0, 0, 0.04], [0, 0.1, 0.034], [0, 0.34, -0.057]], 0.036, "Hemp", "d1ac72")
    m.save()


if __name__ == "__main__":
    rescue()
