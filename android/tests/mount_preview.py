"""Build a private offline grip editor from the owner's Xbox PAKs."""
import argparse
import ctypes as c
import hashlib
import json
import math
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import zlib

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
Vec = c.c_float * 3
Matrix = c.c_float * 16


def bridge(directory):
    lib = Path(directory) / 'preview.so'
    subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-O2', '-Wall', '-Wextra',
                    '-Werror', '-fPIC', '-shared', '-I', HERE.parent,
                    '-I', os.getenv('XR_COMMON', ROOT / 'external/openxr-sdk-source/src/common'),
                    '-I', os.getenv('XR_INCLUDE', ROOT / 'build/openxr-release-api/include'),
                    HERE / 'mount_preview.c', '-lm', '-o', lib], check=True)
    api = c.CDLL(str(lib))
    api.preview_hand.argtypes = [c.c_char_p, c.c_uint, c.c_uint, c.c_uint, Matrix, Vec]
    api.preview_index.argtypes = [c.c_char_p, c.c_uint, Matrix, Vec]
    api.preview_index.restype = None
    api.preview_fit.argtypes = [c.c_uint, Vec, Vec, Vec, Vec]
    api.preview_fit.restype = None
    api.preview_shift.argtypes = [c.c_uint, Vec]
    api.preview_shift.restype = None
    api.preview_model.argtypes = [c.c_uint, c.POINTER(c.c_uint), c.POINTER(c.c_int), Vec]
    api.preview_model.restype = c.c_char_p
    api.preview_target.argtypes = [c.c_uint, c.c_uint, c.c_int, Vec, Matrix]
    api.preview_target.restype = None
    return api


def pak(path):
    buf = path.read_bytes()
    magic, start, size = struct.unpack_from('<4sII', buf)
    if magic != b'P5CK' or start + size > len(buf):
        raise ValueError(path)
    for key, pos, length, packed in struct.iter_unpack('<4I', buf[start:start+size]):
        if not packed and buf[pos:pos+4] == b'\x0c\0\0\0':
            yield key, buf[pos:pos+length]


def models(pak_dir):
    # The archive directory stores CRCs. Level model lists supply readable names.
    labels = {}
    for path in [pak_dir / 'arcade/l_100.pak', pak_dir / 'story/l_2_st.pak']:
        if path.is_file():
            for name in set(re.findall(rb'chrs/([\w-]+)', path.read_bytes())):
                key = zlib.crc32(b'assets/ts/models/chrs/%s/xbox/output/%s.xbr' % (name, name))
                labels[key] = name.decode('ascii')
    for key, buf in dict(pak(pak_dir / 'chr.pak')).items():
        yield labels.get(key, f'XBR {key:08x}'), buf


def skeleton(buf):
    header, = struct.unpack_from('<I', buf, 4)
    count, matrices = struct.unpack_from('<II', buf, header)
    if not 0 < count <= 96 or header < count * 200 or header > len(buf) - 8:
        raise ValueError('Invalid XBR node table')
    return buf[header-count*200:header], count, matrices


def mesh(buf, nodes, index):
    node = nodes[index*200:(index+1)*200]
    start, end = struct.unpack_from('<II', node, 4)
    table, = struct.unpack_from('<I', node, 0xbc)
    if not table or not start:
        return None
    if not start < end <= len(buf):
        raise ValueError('Invalid vertex range')
    vertices = list(struct.iter_unpack('<3f4x', buf[start:end]))
    # Each nonempty batch points to a triangle strip. Unreferenced vertices
    # can contain sentinel coordinates well outside the drawable bounds.
    limit, triangles = len(buf), []
    while table + 8 <= limit:
        offset, length = struct.unpack_from('<II', buf, table)
        table += 8
        if not offset:
            continue
        if offset < table or length > (len(buf) - offset) // 2:
            raise ValueError('Invalid triangle strip')
        limit = min(limit, offset)
        strip = struct.unpack_from(f'<{length}H', buf, offset)
        for a, b, d in zip(strip, strip[1:], strip[2:]):
            if a != b and b != d and a != d:
                triangles.extend((a, b, d))
    used = sorted(set(triangles))
    remap = {v: i for i, v in enumerate(used)}
    points = [vertices[v] for v in used]
    return dict(v=[[round(x, 6) for x in pt] for pt in points], t=[remap[v] for v in triangles])


def inside(point, shape):
    return all(min(axis) - 1e-5 <= x <= max(axis) + 1e-5 for x, axis in zip(point, zip(*shape['v'])))


def transform(m, p):
    return [sum(m[4*j+i] * p[j] for j in range(3)) + m[12+i] for i in range(3)]


def on_hand(shape, local):
    # Calibration points lie on a vertex or edge midpoint. Rounding
    # three coordinates to mm introduces at most sqrt(3)/2 mm error.
    points = shape['v']
    if any(math.dist(local, v) < .0009 for v in points):
        return True
    indices = iter(shape['t'])
    for i, j, k in zip(indices, indices, indices):
        for a, b in ((i, j), (j, k), (k, i)):
            midpoint = tuple((x+y)*.5 for x, y in zip(points[a], points[b]))
            if math.dist(local, midpoint) < .0009:
                return True
    return False


def surface_gap(shape, pose, grip, axis=0):
    """Distance to the closest triangle along one axis through the grip."""
    def project(point):
        v = transform(pose, point)
        return v[axis:] + v[:axis]
    points = [project(point) for point in shape['v']]
    x, y, z = project(grip)
    gap = float('inf')
    indices = iter(shape['t'])
    for i, j, k in zip(indices, indices, indices):
        ax, ay, az = points[i]
        bx, by, bz = points[j]
        cx, cy, cz = points[k]
        det = (by-ay)*(cz-az) - (cy-ay)*(bz-az)
        if abs(det) < 1e-12:
            continue
        u = ((y-ay)*(cz-az) - (z-az)*(cy-ay)) / det
        v = ((by-ay)*(z-az) - (bz-az)*(y-ay)) / det
        if u >= 0 and v >= 0 and u+v <= 1:
            gap = min(gap, abs(ax + u*(bx-ax) + v*(cx-ax) - x))
    return gap


def generate(api, directory):
    guns = dict(pak(directory / 'gun.pak'))
    scenes = [-1, 2, 6, 22, 1, 4, 17, 18]
    items, actors, shifts = [], [], {}
    for i in range(64):
        node, cuff, grip = c.c_uint(), c.c_int(), Vec()
        name = api.preview_model(i, node, cuff, grip)
        if not name:
            continue
        buf = guns[zlib.crc32(b'assets/ts/models/guns/%s/xbox/output/%s.xbr' % (name, name))]
        shape = mesh(buf, skeleton(buf)[0], node.value)
        if not shape or not inside(grip, shape):
            raise ValueError(f'{name} grip outside indexed mesh bounds')
        if not cuff.value:
            pose = Matrix()
            api.preview_target(i, 0, -1, Vec(), pose)
            # Wide props can surround a whole fist. For narrow housings,
            # catch anchors in empty space even inside the overall bounds.
            axes = range(3) if 22 <= i <= 29 or i == 34 else [0]
            gap = min(surface_gap(shape, pose, grip, axis) for axis in axes)
            if gap > .04:
                raise ValueError(f'{name} surface gap {gap*1000:.1f} mm')
        shifts[i] = Vec()
        api.preview_shift(i, shifts[i])
        items.append(dict(id=i, name=name.decode(), cuff=bool(cuff.value), grip=list(grip), mesh=shape))

    tests = empty = fitted = 0
    for name, buf in models(directory):
        nodes, count, matrices = skeleton(buf)
        hands = []
        for side in range(2):
            pose, palm = Matrix(), Vec()
            index = api.preview_hand(nodes, count, matrices, side, pose, palm)
            if index < 0:
                break
            shape = mesh(buf, nodes, index)
            if shape:
                center = struct.unpack_from('<3f', nodes, index*200 + 0x90)
                expected = transform(pose, center)
                if not inside(center, shape) or max(abs(a-b) for a, b in zip(expected, palm)) > 1e-5:
                    raise ValueError(f'{name} hand {side} outside indexed mesh bounds')
            else:
                empty += 1
            offset = Vec()
            api.preview_index(nodes, index, pose, offset)
            if any(offset):
                if not shape:
                    raise ValueError('Index on an empty hand')
                # Check against the actual indexed triangles, allowing for
                # the 1 mm quantisation of the calibration table.
                local = [center[j] + sum(pose[4*j+i]*offset[i] for i in range(3)) for j in range(3)]
                if not on_hand(shape, local):
                    raise ValueError((name, side, 'index outside mesh'))
            fit = {}
            hands.append(dict(mesh=shape, pose=list(pose), palm=list(palm), fit=fit))
            for item in items:
                origin, contact = Vec(), Vec()
                api.preview_fit(item['id'], palm, offset, origin, contact)
                if list(origin) != list(palm):
                    if not shape or not any(offset) or not any(contact) or item['cuff']:
                        raise ValueError('Unexpected index fit')
                    if max(abs(o+c-p-d) for o, c, p, d in zip(origin, contact, palm, offset)) > 1e-5:
                        raise ValueError((name, side, item['id'], 'index mismatch'))
                    fit[item['id']] = list(origin)
                    fitted += 1
                # Share the relative poses across all rigs. The per-hand
                # fitted origin is restored before manual edits in the UI.
                poses = item.setdefault('poses', {})
                for scene in scenes:
                    matrix = Matrix()
                    api.preview_target(item['id'], side, scene, origin, matrix)
                    if not item['cuff']:
                        actual = transform(matrix, item['grip'])
                        # Keep the editor shift in the shared pose. Only
                        # the per-character origin is restored by draw().
                        shift = shifts[item['id']]
                        if max(abs(a-b-s) for a, b, s in zip(actual, origin, shift)) > 1e-5:
                            raise ValueError((name, side, item['id'], scene))
                        for j in range(3):
                            matrix[12+j] -= origin[j]
                    key = f'{side}/{scene}'
                    if key not in poses:
                        poses[key] = list(matrix)
                    elif max(abs(a-b) for a, b in zip(poses[key], matrix)) > 1e-5:
                        raise ValueError('Inconsistent relative transform')
                    tests += 1
            if name == 'cortezarmouredingame':
                # Regression for the default preview, independent of the
                # profile's computed contact. Verify both sides at zero edits.
                pistol = items[0]
                point = transform(pistol['poses'][f'{side}/-1'], (0, .012, .083))
                if 0 not in fit or max(abs(fit[0][j]+point[j]-palm[j]-offset[j]) for j in range(3)) > 1e-5:
                    raise ValueError(f'Default index placement on side {side}')
        if hands:
            actors.append(dict(name=name, hands=hands))
    if not actors or len(items) != 40:
        raise ValueError(f'Unexpected coverage: {len(actors)} rigs, {len(items)} profiles')
    print(f'{len(actors)} rigs, {empty} empty hands, {len(items)} profiles, {tests} transforms, {fitted} index fits')
    return dict(actors=sorted(actors, key=lambda a: a['name'].lower()), items=items)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('pak', type=Path, help='game/pak directory')
    parser.add_argument('output', type=Path, help='private HTML path outside the source tree')
    args = parser.parse_args()
    if args.output.suffix.lower() != '.html' or args.output.resolve().is_relative_to(ROOT / 'android'):
        parser.error('choose a private .html output outside android/')
    with tempfile.TemporaryDirectory() as work:
        data = generate(bridge(work), args.pak)
    # Bind exported adjustments to the meshes, neutral poses and grip points.
    encoded = json.dumps(data, allow_nan=False, separators=(',', ':')).encode()
    data['revision'] = hashlib.sha256(encoded).hexdigest()[:16]
    page = (HERE / 'mount_preview.html').read_text()
    args.output.write_text(page.replace('/*MODEL_DATA*/null', json.dumps(data, allow_nan=False, separators=(',', ':'))))
