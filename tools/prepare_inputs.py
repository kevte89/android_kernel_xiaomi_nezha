#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Validate external Nezha provider ELFs and expose them to the kernel-only graph."""
import argparse
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from module_abi import Module


def main():
    parser = argparse.ArgumentParser(__doc__)
    parser.add_argument('--stock', required=True, type=Path)
    args = parser.parse_args()
    stock = args.stock.resolve()
    names = json.loads((ROOT / 'configs/oem-link-inputs.json').read_text())
    links = ROOT / 'oem-modules'
    links.mkdir(exist_ok=True)
    for name in names:
        candidates = [stock / part / 'lib/modules' / name
                      for part in ['vendor_ramdisk', 'vendor_dlkm', 'system_dlkm']]
        candidates += [stock / name]
        files = [p for p in candidates if p.is_file()]
        if not files:
            raise ValueError(f'Missing original OS4.0.5.0 input: {name}')
        module = Module(files[0])
        for metadata in (ROOT / 'crdroid').glob('**/' + name[:-3] + '.symvers'):
            for line in metadata.read_text().splitlines():
                fields = line.split()
                if len(fields) >= 4:
                    expected = (int(fields[0], 16), fields[3], fields[4] if len(fields) > 4 else '')
                    if module.export_metadata().get(fields[1]) != expected:
                        raise ValueError(f'{name}: actual provider differs from {metadata.relative_to(ROOT)}: {fields[1]}')
        target = links / name
        if target.is_symlink():
            if target.resolve() == files[0].resolve():
                continue
            target.unlink()
        elif target.exists():
            raise ValueError(f'Refusing to overwrite an existing OEM input: {name}')
        target.symlink_to(files[0].resolve())
    print(f'Validated {len(names)} external provider/firmware inputs; binaries remain outside Git.')


if __name__ == '__main__':
    main()
