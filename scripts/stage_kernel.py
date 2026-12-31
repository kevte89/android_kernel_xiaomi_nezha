#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Stage signed GKI and vendor-class modules after strict compatibility checks."""
import argparse
import ast
import json
import shutil
import tarfile
import tempfile
from pathlib import Path
from module_abi import Module, verify, verify_page_flag_contract
from kleaf.module_policy import verify_policy


def copy_changed(source, dest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    if not dest.exists() or source.read_bytes() != dest.read_bytes():
        shutil.copyfile(source, dest)
        dest.chmod(0o644)


def module_source_summary(staged, gki, native):
    names = {name for partition, name in staged}
    source_names = set(gki) | set(native)
    if unused := source_names - names:
        raise ValueError(f'Selected source modules are not staged: {sorted(unused)}')
    return {
        'staged_unique_modules': len(names),
        'source_built_unique_modules': len(names & source_names),
        'retained_original_unique_modules': len(names - source_names),
    }


def main():
    parser = argparse.ArgumentParser(__doc__)
    for name in ['stock', 'dist', 'out', 'module-list']:
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--kernel-kmi', type=int, choices=[6, 7], required=True)
    parser.add_argument('--kernel-version', required=True)
    parser.add_argument('--reference-abi', type=Path, required=True)
    args = parser.parse_args()
    metadata = args.module_list.parent
    native_expected = set((metadata / 'vendor-source-modules.list').read_text().splitlines())
    port_definition = metadata / 'source_ports.bzl'
    definitions = [ast.literal_eval(node.value)
                   for node in ast.parse(port_definition.read_text()).body
                   if isinstance(node, ast.Assign)
                   and len(node.targets) == 1
                   and isinstance(node.targets[0], ast.Name)
                   and node.targets[0].id == 'SOURCE_PORTS']
    if len(definitions) != 1:
        raise ValueError('Missing unique source-port selection')
    port_names = [spec['out'] for spec in definitions[0]]
    if (len(port_names) != len(set(port_names)) or
            any(Path(name).name != name or not name.endswith('.ko') for name in port_names)):
        raise ValueError('Invalid or duplicate source-port output')
    source_ports = set(port_names)
    if source_ports & native_expected:
        raise ValueError('A source port duplicates an existing native module producer')
    stage_names = {
        'vendor_ramdisk': (metadata / 'boot-stage-modules.list').read_text().splitlines(),
        'vendor_dlkm': (metadata / 'vendor-stage-modules.list').read_text().splitlines(),
    }
    if source_ports - set().union(*(set(names) for names in stage_names.values())):
        raise ValueError('Source port is outside the actual Nezha module layout')
    stock_modules = {part: sorted((args.stock / part / 'lib/modules').glob('*.ko'))
                     for part in ['vendor_ramdisk', 'vendor_dlkm']}
    inputs = list(args.dist.glob('*')) + [args.module_list, Path(__file__),
                                         Path(__file__).with_name('module_abi.py'),
                                         metadata / 'module_policy.py',
                                         port_definition,
                                         args.reference_abi]
    page_flag_reference = Path(__file__).with_name('kmi6-pageflags.json')
    if args.kernel_kmi == 6:
        inputs.append(page_flag_reference)
    inputs += list(metadata.glob('*modules.list'))
    inputs += [p for paths in stock_modules.values() for p in paths]
    state = {str(p.resolve()): [p.stat().st_size, p.stat().st_mtime_ns]
             for p in inputs if p.is_file()}
    state_file = args.out / 'input-state.json'
    expected = {Path(line).name for line in args.module_list.read_text().splitlines() if line}
    outputs = [args.out / 'Image', args.out / 'abi-report.json']
    outputs += [args.out / 'system_dlkm' / name for name in expected]
    outputs += [args.out / part / name for part, names in stage_names.items() for name in names]
    output_state = {str(p): [p.stat().st_size, p.stat().st_mtime_ns]
                    for p in outputs if p.is_file()}
    policy = {'kernel_kmi': args.kernel_kmi, 'kernel_version': args.kernel_version,
              'legacy_vendor_kmi': 6}
    current_state = {'inputs': state, 'outputs': output_state, 'policy': policy}
    if state_file.exists() and json.loads(state_file.read_text()) == current_state and len(output_state) == len(outputs):
        print('Kernel artifacts and vendor module inputs unchanged; reusing verified staging')
        return
    release = (args.dist / 'kernel.release').read_text().strip()
    if not release.startswith(f'{args.kernel_version}-android16-{args.kernel_kmi}-'):
        raise ValueError(f'Compiled kernel differs from the selected source: {release}')
    config = (args.dist / 'kernel_aarch64_dot_config').read_text().splitlines()
    required = ['CONFIG_ARM64_4K_PAGES=y', 'CONFIG_MODVERSIONS=y',
                'CONFIG_MODULE_SIG=y', 'CONFIG_MODULE_SIG_ALL=y', 'CONFIG_MODULE_SIG_PROTECT=y',
                'CONFIG_SECURITY_SELINUX=y', 'CONFIG_FS_ENCRYPTION=y',
                'CONFIG_DM_VERITY=y', 'CONFIG_LOCALVERSION="-kevte89-nezha-4k"']
    if missing := [key for key in required if key not in config]:
        raise ValueError(f'Kernel compatibility/security settings missing: {missing}')
    if '-kevte89-nezha-4k' not in release or len(release.encode()) > 64:
        raise ValueError(f'Invalid compiled kernel identity: {release}')
    page_flag_report = (verify_page_flag_contract(args.dist / 'Image', page_flag_reference)
                        if args.kernel_kmi == 6 else None)
    with tempfile.TemporaryDirectory(prefix='module-stage-', dir=args.out) as temp:
        temp = Path(temp)
        with tarfile.open(args.dist / 'system_dlkm_staging_archive.tar.gz') as archive:
            # Extract only regular module payloads; never follow archive symlinks.
            gki = {}
            for entry in archive:
                if entry.isfile() and Path(entry.name).name in expected:
                    name = Path(entry.name).name
                    if name in gki:
                        raise ValueError(f'Duplicate GKI module: {name}')
                    path = temp / name
                    with archive.extractfile(entry) as stream, path.open('wb') as out:
                        shutil.copyfileobj(stream, out)
                    if not path.read_bytes().endswith(b'~Module signature appended~\n'):
                        raise ValueError(f'Unsigned source GKI module: {name}')
                    gki[name] = path
        if missing := expected - gki.keys():
            raise ValueError(f'Missing source-built GKI modules: {sorted(missing)}')
        native = {}
        archives = [('vendor_source_modules.tar.gz', native_expected),
                    ('source_port_modules.tar.gz', source_ports)]
        for filename, selected in archives:
            found = set()
            with tarfile.open(args.dist / filename) as archive:
                for entry in archive:
                    name = Path(entry.name).name
                    if not entry.isfile() or not name.endswith('.ko'):
                        continue
                    if name not in selected:
                        if filename == 'source_port_modules.tar.gz':
                            raise ValueError(f'Unexpected module in {filename}: {name}')
                        # The vendor archive may also contain unchanged link
                        # providers installed for depmod. They are not source
                        # replacements and retain their original selection.
                        continue
                    if name in native:
                        raise ValueError(f'Duplicate native vendor module: {name}')
                    path = temp / ('vendor-' + name)
                    with archive.extractfile(entry) as stream, path.open('wb') as out:
                        shutil.copyfileobj(stream, out)
                    # Preserve the external vendor trust class. GKI signing
                    # changes the loader's permitted-import/export rules.
                    if path.read_bytes().endswith(b'~Module signature appended~\n'):
                        raise ValueError(f'Unexpected signed native vendor module: {name}')
                    native[name] = path
                    found.add(name)
            if missing := selected - found:
                raise ValueError(f'Missing source modules in {filename}: {sorted(missing)}')
        if missing := (native_expected | source_ports) - native.keys():
            raise ValueError(f'Missing compiled vendor modules (no binary fallback): {sorted(missing)}')
        staged = {('system_dlkm', name): gki[name] for name in expected}
        for partition, names in stage_names.items():
            for name in names:
                path = gki.get(name) or native.get(name) or (args.stock / partition / 'lib/modules' / name)
                if not path.is_file():
                    raise ValueError(f'Missing required module: {partition}/{name}')
                staged[partition, name] = path
        # Inspect actual payloads, preserving different partition copies if any.
        modules = [Module(path) for path in dict.fromkeys(staged.values())]
        report = verify(modules, args.dist / 'kernel_aarch64_Module.symvers', release,
                        expected_kmi=args.kernel_kmi, reference_abi=args.reference_abi)
        report['module_loader_policy'] = verify_policy(
            modules, args.dist / 'kernel_aarch64_Module.symvers',
            args.dist / 'module-loader-policy.json', config, gki.values())
        report['source_gki_modules'] = len(gki)
        report['source_vendor_modules'] = len(native)
        report['module_source_summary'] = module_source_summary(staged, gki, native)
        report['additional_source_ports'] = sorted(source_ports)
        if page_flag_report is not None:
            report['page_flag_contract'] = page_flag_report
        for (partition, name), path in staged.items():
            copy_changed(path, args.out / partition / name)
        report_file = temp / 'abi-report.json'
        report_file.write_text(json.dumps(report, indent=2) + '\n')
        copy_changed(report_file, args.out / 'abi-report.json')
        # Publish Image last, so a failed gate cannot leave a packageable kernel.
        copy_changed(args.dist / 'Image', args.out / 'Image')
        pending_state = temp / 'input-state.json'
        output_state = {str(p): [p.stat().st_size, p.stat().st_mtime_ns] for p in outputs}
        pending_state.write_text(json.dumps({'inputs': state, 'outputs': output_state,
                                             'policy': policy}, sort_keys=True) + '\n')
        pending_state.replace(state_file)
        print(json.dumps(report))


if __name__ == '__main__':
    main()
