#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Extract Android module-loader symbol policy from the linked kernel ELF."""
import argparse
import json
import mmap
import struct
from pathlib import Path


def extract_policy(path):
    wanted = {name + suffix for name in
              ('permitted_symbol_imports', 'protected_symbol_exports')
              for suffix in ('', '_count')}
    with Path(path).open('rb') as stream, mmap.mmap(
            stream.fileno(), 0, access=mmap.ACCESS_READ) as data:
        if data[:6] != b'\x7fELF\x02\x01' or struct.unpack_from('<H', data, 18)[0] != 183:
            raise ValueError('Module policy requires the linked AArch64 ELF')
        # A relocatable arm64 kernel is linked as ET_DYN rather than ET_EXEC.
        if struct.unpack_from('<H', data, 16)[0] not in (2, 3):
            raise ValueError('Module policy requires a linked vmlinux')
        offset = struct.unpack_from('<Q', data, 40)[0]
        size, count = struct.unpack_from('<HH', data, 58)
        if size != 64 or not count or offset + size * count > len(data):
            raise ValueError('Invalid linked kernel section table')
        sections = [struct.unpack_from('<IIQQQQIIQQ', data, offset + i * size)
                    for i in range(count)]

        def file_offset(address, length):
            for section in sections:
                _, kind, _, start, position, available, *_ = section
                if kind != 8 and start <= address and address + length <= start + available:
                    result = position + address - start
                    if result + length <= len(data):
                        return result
            raise ValueError(f'Unmapped kernel policy address: {address:#x}')

        symbols = {}
        for section in sections:
            if section[1] != 2:
                continue
            if section[9] != 24 or section[6] >= len(sections):
                raise ValueError('Invalid kernel symbol table')
            names = sections[section[6]]
            for pos in range(section[4], section[4] + section[5], 24):
                name, _, _, index, value, length = struct.unpack_from('<IBBHQQ', data, pos)
                start = names[4] + name
                end = data.find(b'\0', start, names[4] + names[5])
                if end < 0:
                    raise ValueError('Unterminated kernel symbol name')
                symbol = data[start:end].decode()
                if symbol in wanted and index:
                    if symbol in symbols:
                        raise ValueError(f'Duplicate kernel policy symbol: {symbol}')
                    symbols[symbol] = value, length
        if missing := wanted - symbols.keys():
            raise ValueError(f'Missing linked Android module policy: {sorted(missing)}')
        result = {'schema': 1}
        for name in ('permitted_symbol_imports', 'protected_symbol_exports'):
            address, length = symbols[name]
            count_address, count_size = symbols[name + '_count']
            if count_size != 8:
                raise ValueError(f'Invalid kernel policy count: {name}')
            count = struct.unpack_from('<Q', data, file_offset(count_address, 8))[0]
            if count * 8 != length:
                raise ValueError(f'Invalid kernel policy array length: {name}')
            position = file_offset(address, length)
            values = []
            for i in range(count):
                pointer = struct.unpack_from('<Q', data, position + i * 8)[0]
                start = file_offset(pointer, 1)
                end = data.find(b'\0', start, min(start + 4096, len(data)))
                if end < 0:
                    raise ValueError(f'Unterminated kernel policy entry: {name}')
                values.append(data[start:end].decode('ascii'))
            if values != sorted(set(values)):
                raise ValueError(f'Kernel policy is not sorted and unique: {name}')
            result[name] = values
        return result


def verify_policy(modules, symvers, policy_path, config, trusted_paths):
    """Mirror the loader's GKI rights, namespaces, licences and export owners."""
    policy = json.loads(Path(policy_path).read_text())
    if policy.get('schema') != 1:
        raise ValueError('Unsupported linked module policy format')
    permitted = set(policy['permitted_symbol_imports'])
    protected = set(policy['protected_symbol_exports'])
    trusted = {Path(path).resolve() for path in trusted_paths}
    gpl_licenses = {'GPL', 'GPL v2', 'GPL and additional rights',
                    'Dual BSD/GPL', 'Dual MIT/GPL', 'Dual MPL/GPL'}
    symbols, owners, errors = {}, {}, []
    for line in Path(symvers).read_text().splitlines():
        fields = line.split()
        if len(fields) >= 4 and fields[2] == 'vmlinux':
            symbols[fields[1]] = ('vmlinux', int(fields[0], 16), fields[3],
                                  fields[4] if len(fields) > 4 else '')
    owners['vmlinux'] = {'trusted': True, 'proprietary': False}
    records = []
    for module in modules:
        entries = [item.decode().split('=', 1)
                   for item in module.section('.modinfo').split(b'\0') if b'=' in item]
        info = {}
        for key, value in entries:
            info.setdefault(key, value)
        name = info.get('name')
        if not name or name == 'vmlinux':
            raise ValueError(f'Invalid module owner: {module.path}')
        owner = {'trusted': module.path.resolve() in trusted,
                 'proprietary': info.get('license') not in gpl_licenses}
        if name in owners and owners[name] != owner:
            errors.append(f'{name}: inconsistent partition trust or licence')
        owners[name] = owner
        imports = module.undefined()
        namespaces = {value for key, value in entries if key == 'import_ns'}
        records.append((name, imports, namespaces))
        for symbol, (crc, kind, namespace) in module.export_metadata().items():
            entry = (name, crc, kind, namespace)
            if symbol in symbols and symbols[symbol] != entry:
                errors.append(f'{name}: duplicate export {symbol}, owned by {symbols[symbol][0]}')
            symbols[symbol] = entry
            if ('CONFIG_MODULE_SIG_PROTECT=y' in config and
                    not owner['trusted'] and symbol in protected):
                errors.append(f'{name}: vendor module exports protected GKI symbol {symbol}')
    # The loader propagates proprietary taint through dependencies. A GPL
    # consumer cannot combine a tainted producer with GPL-only imports.
    tainted = {name for name, owner in owners.items() if owner['proprietary']}
    while True:
        previous = set(tainted)
        for name, imports, _ in records:
            if any(symbol in symbols and symbols[symbol][0] in tainted for symbol in imports):
                tainted.add(name)
        if tainted == previous:
            break
    checked = 0
    for name, imports, namespaces in records:
        for symbol in sorted(imports):
            if symbol not in symbols:
                # The CRC/undefined-symbol gate reports unresolved symbols.
                continue
            producer, _, kind, namespace = symbols[symbol]
            checked += 1
            if ('CONFIG_TRIM_UNUSED_KSYMS=y' in config and
                    not owners[name]['trusted'] and owners[producer]['trusted'] and
                    symbol not in permitted):
                errors.append(f'{name}: GKI import {symbol} is not permitted')
            if kind == 'EXPORT_SYMBOL_GPL' and name in tainted:
                errors.append(f'{name}: GPL-only import {symbol} with proprietary taint')
            if (namespace and namespace not in namespaces and
                    'CONFIG_MODULE_ALLOW_MISSING_NAMESPACE_IMPORTS=y' not in config):
                errors.append(f'{name}: missing namespace {namespace} for {symbol}')
    if errors:
        raise ValueError('Kernel module-loader policy rejected:\n' + '\n'.join(sorted(set(errors))))
    return {'result': 'passed', 'module_owners_checked': len(owners) - 1,
            'symbol_imports_checked': checked,
            'permitted_gki_imports': len(permitted),
            'protected_gki_exports': len(protected)}


def main():
    parser = argparse.ArgumentParser(__doc__)
    parser.add_argument('--vmlinux', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    args.out.write_text(json.dumps(extract_policy(args.vmlinux), indent=2) + '\n')


if __name__ == '__main__':
    main()
