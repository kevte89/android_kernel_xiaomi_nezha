#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Recover unchanged UFS firmware data from the matching private stock input."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import tempfile

from module_abi import Module


def payload_symbols(module):
    result = {}
    for section in module.sections:
        if section[1] != 2:
            continue
        names = module.section_data(section[6])
        for offset in range(section[4], section[4] + section[5], section[9]):
            name, info, _, index, value, size = struct.unpack_from(
                '<IBBHQQ', module.data, offset)
            if info & 15 != 1 or not 0 < index < len(module.sections):
                continue
            name = names[name:].split(b'\0', 1)[0].decode()
            result[name] = index, value, size
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stock', required=True, type=Path)
    parser.add_argument('--soc', required=True, type=Path)
    args = parser.parse_args()
    expected = json.loads((Path(__file__).parent / 'ufs-firmware.json').read_text())
    original = args.stock / 'vendor_ramdisk/lib/modules/ufs_ffu.ko'
    module = Module(original)
    symbols = payload_symbols(module)
    prepared = {}
    for name, contract in expected['payloads'].items():
        if not re.fullmatch(r'[A-Z0-9_]+', name) or name not in symbols:
            raise ValueError(f'Missing original UFS firmware symbol: {name}')
        index, offset, size = symbols[name]
        section = module.sections[index]
        if section[1] != 1 or size != contract['size'] or offset + size > section[5]:
            raise ValueError(f'Unexpected UFS firmware extent: {name}')
        payload = module.section_data(index)[offset:offset + size]
        if hashlib.sha256(payload).hexdigest() != contract['sha256']:
            raise ValueError(f'UFS firmware differs from {expected["firmware"]}: {name}')
        prepared[name] = payload
    # Validate every input before publishing any output. These are firmware
    # bytes only; the updater itself is compiled from its C and assembly sources.
    destination = args.soc / 'drivers/mi_ufs/source-candidates/ffu-nezha/firmware'
    destination.mkdir(parents=True, exist_ok=True)
    for name, payload in prepared.items():
        output = destination / (name + '.bin')
        if output.is_file() and output.read_bytes() == payload:
            continue
        temporary = None
        try:
            with tempfile.NamedTemporaryFile(dir=destination, delete=False) as stream:
                temporary = stream.name
                stream.write(payload)
                os.fchmod(stream.fileno(), 0o644)
            os.replace(temporary, output)
        finally:
            if temporary and os.path.exists(temporary):
                os.unlink(temporary)
    print(f'Prepared {len(prepared)} unchanged Nezha UFS firmware payloads')


if __name__ == '__main__':
    main()
