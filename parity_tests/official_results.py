"""Read the reviewed official results or explicitly generate a new review candidate."""
import argparse
import hashlib
import json
from pathlib import Path
import tempfile

from reference_manifest import REFERENCES, digest, verify_openvsp

HERE = Path(__file__).resolve().parent
BASELINE = HERE / 'official-3.57.1.json'
MANIFEST = REFERENCES / 'openvsp-3.57.1-manifest.json'
EXPECTED_SHA256 = 'ffff70a5014e70000be61b9a915bf0d6a95ff04df6f43a805ac3c9cbf39cb4dd'


def inputs():
    # Ignore checkout line endings, but invalidate results for any worker change.
    return dict(manifest=digest(MANIFEST), workers={
        name: hashlib.sha256((HERE / name).read_bytes().replace(b'\r\n', b'\n')).hexdigest()
        for name in ('run_case.py', 'run_geometry_case.py', 'run_geometry_parity.py',
                     'run_parity_tests.py')
    })


def validate(data):
    from run_geometry_case import CASES as geometry
    from run_parity_tests import CASES, COEFFICIENTS, flatten
    if data['inputs'] != inputs():
        raise ValueError('Official inputs changed. Regenerate and review parity data.')
    if set(data['geometry']) != set(geometry) or set(data['solver']) != {
            f'{m}_{a}' for m, a in CASES}:
        raise ValueError('Incomplete official case inventory')
    for result in data['geometry'].values():
        if not flatten(result):
            raise ValueError('Missing official geometry data')
    for key, result in data['solver'].items():
        if key != result['mode'] + '_' + result['analysis'] or not (
                result['history'] and result['mass_properties']):
            raise ValueError('Invalid official solver data: ' + key)
        if key.endswith('_stab'):
            if not all(result['stability'][0].get('ParityWing_SS_CONT_0_' + c)
                       for c in COEFFICIENTS):
                raise ValueError('Missing official control derivatives: ' + key)


def load():
    verify_openvsp()
    raw = BASELINE.read_bytes()
    if hashlib.sha256(raw).hexdigest() != EXPECTED_SHA256:
        raise ValueError('Official parity results checksum mismatch')
    data = json.loads(raw)
    validate(data)
    return data


def generate(output):
    from run_geometry_case import CASES as geometry
    from run_geometry_parity import run
    from run_parity_tests import CASES, DEFAULT_OFFICIAL, run_case
    from run_state_sweep_regression import INPUT_SUFFIXES
    verify_openvsp()
    data = dict(inputs=inputs(), geometry={}, solver={}, fixtures={})
    with tempfile.TemporaryDirectory() as tmp:
        for case in geometry:
            data['geometry'][case] = run(DEFAULT_OFFICIAL, case, Path(tmp)/case, 600)
        for mode, analysis in CASES:
            key = mode + '_' + analysis
            directory = Path(tmp)/key
            data['solver'][key] = run_case(DEFAULT_OFFICIAL, mode, analysis, directory, 600)
            if analysis == 'base':
                data['fixtures'][mode] = {
                    p.name: p.read_bytes().decode('ascii') for p in directory.glob('parity_wing*')
                    if p.suffix.lower() in INPUT_SUFFIXES}
    validate(data)
    with output.open('x', encoding='utf-8', newline='\n') as stream:
        json.dump(data, stream, sort_keys=True, allow_nan=False, separators=(',', ':'))
        stream.write('\n')
    print(digest(output))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    generate(parser.parse_args().output)
