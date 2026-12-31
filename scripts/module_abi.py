#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Read AArch64 module versions without executing or modifying vendor ELFs."""
import struct
import re
import json
from pathlib import Path


def verify_page_flag_contract(image, reference):
    """Check real inline memory-flag values, which symbol CRCs do not cover."""
    policy = json.loads(Path(reference).read_text())
    data = Path(image).read_bytes()
    offset = -1
    while True:
        offset = data.find(b'\x9f\xeb\x01\x00', offset + 1)
        if offset < 0:
            raise ValueError('Compiled Image has no valid pageflags BTF contract')
        if offset + 24 > len(data):
            continue
        _, _, _, header, type_off, type_len, str_off, str_len = struct.unpack_from(
            '<HBBIIIII', data, offset)
        base = offset + header
        if header < 24 or base + max(type_off + type_len, str_off + str_len) > len(data):
            continue
        strings = data[base + str_off:base + str_off + str_len]
        if b'\0pageflags\0' in strings:
            break

    def name(index):
        end = strings.find(b'\0', index)
        if not 0 <= index < len(strings) or end < 0:
            raise ValueError('Invalid compiled BTF string offset')
        return strings[index:end].decode()

    extra = {0: 0, 1: 4, 2: 0, 3: 12, 7: 0, 8: 0, 9: 0,
             10: 0, 11: 0, 12: 0, 14: 4, 16: 0, 17: 4, 18: 0}
    variable = {4: 12, 5: 12, 6: 8, 13: 8, 15: 12, 19: 12}
    position, end = base + type_off, base + type_off + type_len
    while position + 12 <= end:
        n, info, _ = struct.unpack_from('<III', data, position)
        kind, count = (info >> 24) & 31, info & 65535
        members = position + 12
        if kind not in variable and kind not in extra:
            raise ValueError(f'Unsupported compiled BTF type {kind}')
        position = members + (variable[kind] * count if kind in variable else extra[kind])
        if position > end:
            raise ValueError('Truncated compiled BTF type')
        if kind != 6 or name(n) != policy['enum']:
            continue
        actual = {}
        for i in range(count):
            member, value = struct.unpack_from('<Ii', data, members + i * 8)
            actual[name(member)] = value
        # Preserve every original flag/alias bit, but allow explicitly named
        # append-only extensions. Linux 6.12.122 uses the fifth OEM flag in
        # readahead/vmscan; it must remain functional after the original bits.
        expected = dict(policy['values'])
        tail = policy.get('append_only', {})
        extensions = actual.keys() - expected.keys()
        if unknown := extensions - tail.keys():
            raise ValueError(f'Unexpected Nezha KMI6 page flags: {sorted(unknown)}')
        expected.update({key: tail[key] for key in extensions})
        expected['__NR_PAGEFLAGS'] += len(extensions)
        differences = {key: {'expected': expected.get(key), 'actual': actual.get(key)}
                       for key in sorted(expected.keys() | actual.keys())
                       if expected.get(key) != actual.get(key)}
        if differences:
            raise ValueError('Incompatible Nezha KMI6 page-flag bit layout: ' +
                             json.dumps(differences, sort_keys=True))
        return {'result': 'passed', 'values_checked': len(expected),
                'legacy_flag_values_checked': len(policy['values']) - 1,
                'append_only_flags': {key: tail[key] for key in sorted(extensions)},
                'reference': policy['reference']}
    raise ValueError('Compiled Image BTF does not define pageflags')


class Module:
    def __init__(self, path):
        self.path = Path(path)
        self.data = self.path.read_bytes()
        if self.data[:6] != b'\x7fELF\x02\x01':
            raise ValueError(f'Not ELF64 little-endian: {path}')
        if struct.unpack_from('<H', self.data, 18)[0] != 183:
            raise ValueError(f'Not AArch64: {path}')
        off = struct.unpack_from('<Q', self.data, 40)[0]
        size, count, strings = struct.unpack_from('<HHH', self.data, 58)
        if size != 64 or not count:
            raise ValueError(f'Unsupported section table: {path}')
        self.sections = [struct.unpack_from('<IIQQQQIIQQ', self.data, off + n * size)
                         for n in range(count)]
        names = self.section_data(strings)
        self.index = {names[s[0]:].split(b'\0', 1)[0].decode(): i
                      for i, s in enumerate(self.sections)}

    def section_data(self, index):
        section = self.sections[index]
        return self.data[section[4]:section[4] + section[5]]

    def section(self, name):
        return self.section_data(self.index[name]) if name in self.index else b''

    def info(self):
        return dict(x.decode().split('=', 1) for x in self.section('.modinfo').split(b'\0')
                    if b'=' in x)

    def imports(self):
        # Android16/Rust modules carry extended versions, including names >55B.
        names, crcs = self.section('__version_ext_names'), self.section('__version_ext_crcs')
        if names or crcs:
            names = names.rstrip(b'\0').split(b'\0')
            if len(crcs) != len(names) * 4:
                raise ValueError(f'Invalid extended versions: {self.path}')
            return {name.decode(): struct.unpack_from('<I', crcs, n * 4)[0]
                    for n, name in enumerate(names)}
        versions = self.section('__versions')
        if not versions or len(versions) % 64:
            raise ValueError(f'Missing/invalid module versions: {self.path}')
        return {versions[n + 8:n + 64].split(b'\0', 1)[0].decode():
                struct.unpack_from('<Q', versions, n)[0] for n in range(0, len(versions), 64)}

    def exports(self):
        result = {}
        for section in self.sections:
            if section[1] != 2:  # SHT_SYMTAB
                continue
            names = self.section_data(section[6])
            for n in range(section[4], section[4] + section[5], section[9]):
                name, _, _, index, value, _ = struct.unpack_from('<IBBHQQ', self.data, n)
                symbol = names[name:].split(b'\0', 1)[0].decode()
                if not symbol.startswith('__crc_'):
                    continue
                if index == 0xfff1:  # SHN_ABS
                    crc = value
                elif 0 < index < len(self.sections):
                    crc = struct.unpack_from('<I', self.section_data(index), value)[0]
                else:
                    raise ValueError(f'Unresolved export CRC: {self.path}: {symbol}')
                result[symbol[6:]] = crc
        return result

    def undefined(self):
        result = set()
        for section in self.sections:
            if section[1] != 2:
                continue
            names = self.section_data(section[6])
            for n in range(section[4], section[4] + section[5], section[9]):
                name, info, _, index, _, _ = struct.unpack_from('<IBBHQQ', self.data, n)
                if index == 0 and info >> 4 == 1:  # SHN_UNDEF, STB_GLOBAL; not weak
                    symbol = names[name:].split(b'\0', 1)[0].decode()
                    if symbol:
                        result.add(symbol)
        return result

    def export_metadata(self):
        """Return the real producer's CRC, export class and namespace.

        This is input to Kleaf's standard ddk_prebuilt_module dependency rule,
        never a replacement for checking the final compiled module imports.
        """
        symbols = {}
        for section in self.sections:
            if section[1] != 2:
                continue
            names = self.section_data(section[6])
            for n in range(section[4], section[4] + section[5], section[9]):
                name, _, _, index, value, _ = struct.unpack_from('<IBBHQQ', self.data, n)
                symbol = names[name:].split(b'\0', 1)[0].decode()
                symbols[symbol] = (index, value)
        result = {}
        for symbol, crc in self.exports().items():
            index, _ = symbols['__ksymtab_' + symbol]
            if index == self.index.get('__ksymtab_gpl'):
                export = 'EXPORT_SYMBOL_GPL'
            elif index == self.index.get('__ksymtab'):
                export = 'EXPORT_SYMBOL'
            else:
                raise ValueError(f'Unknown export class: {self.path}: {symbol}')
            index, value = symbols['__kstrtabns_' + symbol]
            namespace = self.section_data(index)[value:].split(b'\0', 1)[0].decode()
            result[symbol] = (crc, export, namespace)
        return result


def reference_versions(path):
    """Read published export versions from ACK's text STG reference.

    These are validation inputs only. They are never supplied to modpost or
    written into a kernel/module; actual versions come from compilation.
    """
    result = {}
    for block in re.finditer(r'^elf_symbol \{\n(.*?)^\}',
                             Path(path).read_text(), re.M | re.S):
        name = re.search(r'^  name: "([^"]+)"$', block[1], re.M)
        crc = re.search(r'^  crc: (0x[0-9a-f]+)$', block[1], re.M)
        if name and crc:
            value = int(crc[1], 16)
            if name[1] in result and result[name[1]] != value:
                raise ValueError(f'Conflicting pinned ABI reference: {name[1]}')
            result[name[1]] = value
    if 'module_layout' not in result:
        raise ValueError(f'Pinned ABI reference lacks module_layout: {path}')
    return result


def verify_reference_contract(compiled_versions, reference):
    """Keep the real GKI contract, as well as the separate legacy-module gate."""
    expected = reference_versions(reference)
    errors = []
    for name, crc in expected.items():
        if name not in compiled_versions:
            errors.append(f'{name}: missing pinned GKI export')
        elif compiled_versions[name] != crc:
            errors.append(f'{name}: compiled {compiled_versions[name]:08x} '
                          f'!= pinned GKI {crc:08x}')
    if errors:
        raise ValueError('Compiled kernel violates the pinned GKI contract:\n'
                         + '\n'.join(errors))
    return len(expected)


def verify(modules, symvers, release, expected_kmi=6, reference_abi=None):
    # Check the actual maintained interface, not only its release label.
    # The 6.12.122 Nezha KMI6 port restores the real pre-thaw structures and
    # interfaces; the separate KMI7 development snapshot remains archived.
    if expected_kmi not in (6, 7):
        raise ValueError(f'Unsupported source KMI generation: {expected_kmi}')
    if reference_abi is None:
        raise ValueError('A pinned official GKI ABI reference is required')
    if f'-android16-{expected_kmi}-' not in release or not release.startswith('6.12.'):
        raise ValueError(f'Wrong GKI/KMI branch: {release}')
    kernel = {}
    compiled_versions = {}
    for line in Path(symvers).read_text().splitlines():
        fields = line.split()
        if len(fields) >= 3:
            compiled_versions[fields[1]] = int(fields[0], 16)
            if fields[2] == 'vmlinux':
                kernel[fields[1]] = int(fields[0], 16)
    if 'module_layout' not in kernel:
        raise ValueError('Kernel symbol versions missing module_layout')
    reference_checked = (verify_reference_contract(compiled_versions, reference_abi)
                         if reference_abi is not None else 0)
    exports = dict(kernel)
    for module in modules:
        for symbol, crc in module.exports().items():
            if symbol in exports and exports[symbol] != crc:
                raise ValueError(f'Conflicting export CRC: {symbol} in {module.path}')
            exports[symbol] = crc
    errors = []
    magic = None
    for module in modules:
        info, imports = module.info(), module.imports()
        version = info.get('vermagic', '')
        suffix = version.partition(' ')[2]
        if not magic:
            magic = suffix
        if suffix != magic or 'modversions' not in suffix:
            errors.append(f'{module.path.name}: incompatible vermagic {version}')
        if not any(f'-android16-{kmi}-' in version.split(' ')[0]
                   for kmi in {6, expected_kmi}):
            errors.append(f'{module.path.name}: incorrect KMI generation {version}')
        for symbol in module.undefined() - exports.keys():
            errors.append(f'{module.path.name}: unresolved symbol {symbol}')
        for symbol, crc in imports.items():
            if symbol not in exports:
                errors.append(f'{module.path.name}: unavailable versioned symbol {symbol}')
            elif exports[symbol] != crc:
                errors.append(f'{module.path.name}: CRC mismatch {symbol}: '
                              f'{crc:08x} != {exports[symbol]:08x}')
    if errors:
        raise ValueError('Kernel/module compatibility rejected:\n' + '\n'.join(errors))
    return {'release': release, 'kernel_kmi': expected_kmi,
            'legacy_vendor_kmi': 6, 'modules_checked': len(modules),
            'kernel_exports_checked': len(kernel), 'vermagic_flags': magic,
            'pinned_gki_exports_checked': reference_checked,
            'result': 'symbol CRC and KMI checks passed; device validation pending'}

