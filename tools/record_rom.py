#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Associate a completed source build with an actual Fastboot ROM archive."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def sha256(path):
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(8 * 1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def main():
    parser = argparse.ArgumentParser(__doc__)
    parser.add_argument('--rom', required=True, type=Path)
    parser.add_argument('--kernel-out', required=True, type=Path)
    parser.add_argument('--out', required=True, type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as temporary:
        current = Path(temporary) / 'source-state.json'
        subprocess.run(['python3', str(ROOT / 'tools/verify_sources.py'), '--record', str(current)], check=True)
        before = args.kernel_out / 'source-state-before.json'
        after = args.kernel_out / 'source-state-after.json'
        if not before.is_file() or not after.is_file() or before.read_bytes() != after.read_bytes() or current.read_bytes() != after.read_bytes():
            raise ValueError('No matching completed source-build attestation; do not label a stale build as this release')
        compiled = args.kernel_out / 'staged/Image'
        report = json.loads((args.kernel_out / 'staged/abi-report.json').read_text())
        source_state = json.loads(current.read_text())
        summary = report['module_source_summary']
        if (report['release'] != source_state['kernel_release'] or
                summary['source_built_unique_modules'] != len(source_state['source_modules']) or
                summary['retained_original_unique_modules'] != source_state['original_modules']):
            raise ValueError('Completed staging differs from the pinned release selection')
        with zipfile.ZipFile(args.rom) as archive:
            boot = archive.read('boot.img')
        if boot[:8] != b'ANDROID!' or struct.unpack_from('<I', boot, 40)[0] != 4:
            raise ValueError('Expected the Nezha boot v4 image')
        size = struct.unpack_from('<I', boot, 8)[0]
        payload = boot[4096:4096 + size]
        if len(payload) != size or compiled.read_bytes() != payload:
            raise ValueError('The ROM boot image differs from this completed kernel build')
        record = {'schema': 1, 'rom_filename': args.rom.name, 'rom_sha256': sha256(args.rom),
                  'kernel_sha256': hashlib.sha256(payload).hexdigest(),
                  'kernel_release': report['release'], 'sources': json.loads(current.read_text()),
                  'module_source_summary': report['module_source_summary'],
                  'device_validation': 'record separately; a source/build match does not prove a successful boot'}
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(json.dumps(record, indent=2) + '\n')
    print('Recorded matching ROM/kernel/source identity; publication still requires review.')


if __name__ == '__main__':
    main()
