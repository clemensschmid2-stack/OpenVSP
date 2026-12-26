"""Contract checks for the immutable official comparison data."""
import json

import pytest

import official_results as reference


def test_published_results_match_workers_and_reference():
    data = reference.load()
    assert set(data['fixtures']) == {'thin', 'thick'}
    for fixture in data['fixtures'].values():
        assert 'NumberOfControlGroups = 1' in fixture['parity_wing.vspaero']
        assert fixture['parity_wing.vspgeom'].startswith('# vspgeom')


def test_changed_results_are_not_used(tmp_path, monkeypatch):
    file = tmp_path / 'edited.json'
    file.write_bytes(reference.BASELINE.read_bytes() + b' ')
    monkeypatch.setattr(reference, 'BASELINE', file)
    monkeypatch.setattr(reference, 'verify_openvsp', lambda: None)
    with pytest.raises(ValueError, match='checksum'):
        reference.load()


@pytest.mark.parametrize('change', ['manifest', 'worker', 'case', 'control'])
def test_stale_or_partial_reference_fails(change):
    data = json.loads(reference.BASELINE.read_bytes())
    if change == 'manifest':
        data['inputs']['manifest'] = 'other'
    elif change == 'worker':
        data['inputs']['workers']['run_case.py'] = 'other'
    elif change == 'case':
        del data['geometry']['mass_shell']
    else:
        del data['solver']['thin_stab']['stability'][0]['ParityWing_SS_CONT_0_CFx']
    with pytest.raises(ValueError):
        reference.validate(data)
