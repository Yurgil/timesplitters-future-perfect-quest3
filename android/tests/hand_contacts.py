"""Rebuild hand_contacts.inc from the same local PAKs used by mount_preview.py."""
import argparse
import math
import struct
import tempfile
from pathlib import Path

from mount_preview import HERE, Matrix, Vec, bridge, mesh, models, skeleton


def fingertip(shape, center):
    # In the hand bone frame +X runs from wrist to fingertips and -Y is
    # the index side. Look for a distinct end edge, not the fist's AABB.
    if not shape or len(shape['v']) < 20:
        return None
    points = shape['v']
    front = max(v[0] for v in points)
    if not .12 < front < .32:
        return None
    candidates = []
    indices = iter(shape['t'])
    for i, j, k in zip(indices, indices, indices):
        for a, b in ((points[i], points[j]), (points[j], points[k]), (points[k], points[i])):
            height = abs(a[1]-b[1])
            if (min(a[0], b[0]) > front-.024 and abs(a[0]-b[0]) < .008
                    and abs(a[2]-b[2]) < .010 and .007 < height < .053
                    and min(a[1], b[1]) < -.015 and max(a[1], b[1]) < -.002):
                mid = tuple((x+y)*.5 for x, y in zip(a, b))
                if .05 < math.dist(mid, center) < .16:
                    candidates.append((mid[0], height, mid))
    if candidates:
        return max(candidates)[2]

    # Some gloves taper to a single vertex instead of an end edge.
    # Require a short pair of edges bracketing it on the same digit.
    tip = max((v for v in points if v[1] < -.015 and v[0] > front-.024), default=None)
    if tip and .05 < math.dist(tip, center) < .16:
        neighbours = []
        indices = iter(shape['t'])
        for triangle in zip(indices, indices, indices):
            if any(points[i] == tip for i in triangle):
                neighbours.extend(points[i][1]-tip[1] for i in triangle
                                  if 0 <= tip[0]-points[i][0] < .022 and abs(points[i][2]-tip[2]) < .012)
        if any(.007 < dy < .025 for dy in neighbours) and any(-.025 < dy < -.007 for dy in neighbours):
            return tip
    return None


def contacts(api, directory):
    offsets = {}
    for name, buf in models(directory):
        nodes, count, matrices = skeleton(buf)
        for side in range(2):
            index = api.preview_hand(nodes, count, matrices, side, Matrix(), Vec())
            if index < 0:
                break
            start = index*200 + 0x90
            bounds = nodes[start:start+24]
            center = struct.unpack_from('<3f', bounds)
            tip = fingertip(mesh(buf, nodes, index), center)
            offset = tuple(round((x-y)*1000) for x, y in zip(tip, center)) if tip else None
            key = 2166136261
            for byte in bounds:
                key = ((key ^ byte)*16777619) & 0xffffffff
            if offsets.setdefault(key, offset) != offset:
                raise ValueError(f'Conflicting hand bounds for {name} side {side}')
    return ''.join(f'    {{0x{key:08x}u, {v[0]}, {v[1]}, {v[2]}}},\n'
                   for key, v in sorted(offsets.items()) if v)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('pak', type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        table = contacts(bridge(work), args.pak)
    (HERE.parent / 'hand_contacts.inc').write_text(table)
