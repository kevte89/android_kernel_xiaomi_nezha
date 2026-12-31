#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Verify a tagged source release and its pinned public build dependencies."""
import argparse
import ast
import hashlib
import json
from pathlib import Path
import re
import subprocess
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]


def git(path, *args):
    return subprocess.check_output(['git', '-C', str(path), *args], text=True).strip()


def read_json(path):
    return json.loads(path.read_text())


def main():
    parser = argparse.ArgumentParser(__doc__)
    parser.add_argument('--record', type=Path)
    parser.add_argument('--stamp', action='store_true', help='Write Kleaf source-origin metadata after verification')
    args = parser.parse_args()
    name = read_json(ROOT / 'configs/release.json')['release']
    if not re.fullmatch(r'crdroid-13\.2-[0-9]{8}', name):
        raise ValueError('Invalid release tag')
    head = git(ROOT, 'rev-parse', 'HEAD')
    if git(ROOT, 'rev-parse', f'refs/tags/{name}^{{commit}}') != head:
        raise ValueError(f'Check out {name} before building this release')
    if git(ROOT, 'status', '--porcelain', '--untracked-files=normal'):
        raise ValueError('Source worktree is not clean; commit and record a new source release')
    records = {'kernel': head}
    components = read_json(ROOT / 'configs/source-revisions.json')
    for path, spec in components.items():
        if git(ROOT, 'rev-parse', f'HEAD:{path}') != spec['tree']:
            raise ValueError(f'{path}: source tree differs from its canonical revision')
        if 'history' in spec:
            history = ROOT / spec['history']['file']
            patch = history.read_bytes()
            if hashlib.sha256(patch).hexdigest() != spec['history']['sha256']:
                raise ValueError(f'{path}: source history checksum mismatch')
            commits = re.findall(rb'^From ([0-9a-f]{40}) Mon Sep 17 00:00:00 2001$', patch, re.M)
            if [x.decode() for x in commits] != spec['history']['original_commits']:
                raise ValueError(f'{path}: original source commit identities changed')
    for spec in ET.parse(ROOT / 'manifests/default.xml').getroot().findall('project'):
        path = spec.get('path')
        if path == 'kernel':
            if spec.get('name') != 'kevte89/android_kernel_xiaomi_nezha' or spec.get('revision') != 'refs/tags/' + name:
                raise ValueError('Manifest must select this repository and release tag')
            continue
        if not path.startswith('kernel/'):
            raise ValueError(f'Unexpected project path: {path}')
        project = ROOT / path.removeprefix('kernel/')
        if not project.is_dir():
            raise ValueError(f'Missing dependency: {path}; sync manifests/default.xml')
        expected = spec.get('revision')
        actual = git(project, 'rev-parse', 'HEAD')
        if actual != expected or git(project, 'status', '--porcelain', '--untracked-files=no'):
            raise ValueError(f'{path}: expected clean public revision {expected}, found {actual}')
        records[path] = actual
    parsed = ast.parse((ROOT / 'crdroid/source_ports.bzl').read_text())
    ports = next(ast.literal_eval(n.value) for n in parsed.body if isinstance(n, ast.Assign)
                 and isinstance(n.targets[0], ast.Name) and n.targets[0].id == 'SOURCE_PORTS')
    selected = {Path(v).name for f in ['gki-modules.list', 'vendor-source-modules.list']
                for v in (ROOT / 'crdroid' / f).read_text().splitlines() if v and not v.startswith('#')}
    selected.update(p['out'] for p in ports)
    release_dir = ROOT / 'releases' / name
    release = read_json(release_dir / 'release.json')
    modules = read_json(release_dir / 'modules.json')
    source_names = {m['module'] for m in modules if m['vermagic'].startswith(release['kernel_release'] + ' ')}
    if (selected != source_names or len(selected) != release['source_built_module_names']
            or len(modules) != release['total_unique_module_names']):
        raise ValueError('Build selection differs from the actual released module set')
    config = ROOT / 'configs/nezha_gki.config'
    if hashlib.sha256(config.read_bytes()).hexdigest() != release['kernel_config_sha256']:
        raise ValueError('Recorded kernel configuration changed')
    if args.stamp:
        for path, spec in components.items():
            data = {'SCMVERSION': '-g' + spec['revision'][:12] + spec.get('scm_suffix', ''),
                    'SOURCE_DATE_EPOCH': spec['source_date_epoch']}
            output = ROOT / path / 'workspace_status.json'
            content = json.dumps(data, sort_keys=True) + '\n'
            if not output.exists() or output.read_text() != content:
                output.write_text(content)
    result = {'schema': 1, 'release': name, 'projects': records, 'components': components,
              'kernel_release': release['kernel_release'], 'source_modules': sorted(selected),
              'original_modules': release['original_module_names']}
    if args.record:
        args.record.parent.mkdir(parents=True, exist_ok=True)
        args.record.write_text(json.dumps(result, indent=2, sort_keys=True) + '\n')
    print(f'Verified {name}: {len(records)} pinned projects, {len(selected)} source modules; '
          f'{release["original_module_names"]} original modules still required.')


if __name__ == '__main__':
    main()
