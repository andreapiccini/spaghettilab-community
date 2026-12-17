#!/usr/bin/env python3
"""Audit effective project flags and the retained SDK feature profile in a build."""
import argparse
import json
from pathlib import Path, PurePosixPath
import os
import re
import shlex
import subprocess


def sdk_config(path):
    values = {}
    for line in path.read_text().splitlines():
        if line.startswith('CONFIG_') and '=' in line:
            key, value = line.split('=', 1)
            values[key] = value
        elif line.startswith('# CONFIG_') and line.endswith(' is not set'):
            values[line[2:-11]] = 'n'
    return values


def config_path(build):
    cache = build/'CMakeCache.txt'
    if cache.exists():
        match = re.search(r'^SDKCONFIG:[^=]+=(.+)$', cache.read_text(), re.M)
        if match:
            return Path(match[1])
    return build/'sdkconfig'



def command_arguments(entry):
    """Expand GCC response files before checking effective protection flags."""
    initial = entry.get('arguments') or shlex.split(entry['command'], posix=os.name != 'nt')
    directory = Path(entry['directory'])
    def expand(arguments, active):
        result = []
        for argument in arguments:
            if not argument.startswith('@'):
                result.append(argument)
                continue
            path = Path(argument[1:])
            if not path.is_absolute():
                path = directory/path
            path = path.resolve()
            if path in active:
                raise ValueError('Cyclic compiler response file')
            result.extend(expand(shlex.split(path.read_text(), posix=os.name != 'nt'), active | {path}))
        return result
    return expand(initial, set())


def same_empty_elf_stub(entry, arguments, build, source_root, baseline):
    """The SDK executable's empty anchor has no -O flag even in the baseline.

    This is not an SDK component exception: require the exact empty file,
    target, baseline command and every expanded flag, with only roots mapped.
    """
    if baseline is None:
        return False
    source = build/'project_elf_src_esp32s3.c'
    if Path(entry['file']).resolve() != source.resolve() or source.read_bytes() != b'':
        return False
    before_build = Path(baseline)
    before_source = before_build/source.name
    if before_source.read_bytes() != b'':
        return False
    commands = json.loads((before_build/'compile_commands.json').read_text())
    matches = [item for item in commands if Path(item['file']).resolve() == before_source.resolve()]
    if len(matches) != 1:
        return False
    cache = (before_build/'CMakeCache.txt').read_text()
    home = re.search(r'^CMAKE_HOME_DIRECTORY:[^=]+=(.+)$', cache, re.M)
    if not home:
        return False
    def normalized(args, build_root, src_root):
        result = list(args)
        for root, label in ((build_root, '<BUILD>'), (src_root, '<SOURCE>')):
            for spelling in sorted({str(root), str(root.resolve())}, key=len, reverse=True):
                result = [arg.replace(spelling, label) for arg in result]
        return result
    return normalized(arguments, build, source_root) == normalized(
        command_arguments(matches[0]), before_build, Path(home[1]))


def audit(build, baseline=None, require_elf=False, nm='xtensa-esp32s3-elf-nm'):
    build = Path(build)
    manifest = json.loads((build/'sbb-compiler-profile.json').read_text())
    modes = {'sdk-default': '-Og', 'performance': '-O2', 'size': '-Os'}
    if manifest.get('profile') not in modes:
        raise ValueError('Unknown compiler profile in build manifest')
    expected = modes[manifest['profile']]
    if manifest.get('project_flag') != ('' if manifest['profile'] == 'sdk-default' else expected):
        raise ValueError('Profile name and flag disagree')
    cfg = sdk_config(config_path(build))
    for key in ('CONFIG_COMPILER_OPTIMIZATION_DEBUG',
                'CONFIG_FREERTOS_TASK_FUNCTION_WRAPPER',
                'CONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_ENABLE'):
        if cfg.get(key) != 'y':
            raise ValueError('Required SDK protection missing: '+key)
    if cfg.get('CONFIG_COMPILER_OPTIMIZATION_ASSERTION_LEVEL') != '2':
        raise ValueError('SDK assertion level changed')
    if baseline is not None:
        before = sdk_config(config_path(Path(baseline)))
        changes = {key: [before.get(key), cfg.get(key)] for key in before.keys() | cfg.keys()
                   if before.get(key) != cfg.get(key)}
        if changes:
            raise ValueError('SDK configuration changed: '+json.dumps(changes, sort_keys=True))
    targets = {entry['target'] for entry in manifest['components']}
    if len(targets) != len(manifest['components']):
        raise ValueError('Duplicate project compiler target')
    for component in manifest['components']:
        path = PurePosixPath(component['path'].replace('\\', '/'))
        if (path.is_absolute() or '..' in path.parts or not path.parts or
                path.parts[0] not in ('app', 'middleware', 'platform', 'lib', 'bsp')):
            raise ValueError('Invalid project component path')
    cache = (build/'CMakeCache.txt').read_text()
    home = re.search(r'^CMAKE_HOME_DIRECTORY:[^=]+=(.+)$', cache, re.M)
    if not home:
        raise ValueError('Missing source-root identity in compiler build')
    source_root = Path(home[1]).resolve()
    if not targets or manifest.get('sdk_optimization') != 'debug' or not manifest.get('sdk_task_wrapper'):
        raise ValueError('Invalid compiler scope/protection manifest')
    project, sdk, assembly, empty_stubs = [], [], [], []
    for entry in json.loads((build/'compile_commands.json').read_text()):
        args = command_arguments(entry)
        output = entry.get('output')
        if not output:
            try:
                output = args[args.index('-o')+1]
            except (ValueError, IndexError) as error:
                raise ValueError('Compiler command has no explicit output') from error
        match = re.search(r'CMakeFiles/([^/]+)\.dir/', output.replace('\\', '/'))
        if not match:
            raise ValueError('Cannot identify compiler target: '+output)
        target = match[1]
        opts = [arg for arg in args if re.fullmatch(r'-O(?:[0-3gsz]|fast)?', arg)]
        if any(arg in ('-ffast-math', '-Ofast') or arg.startswith(('-flto', '-DNDEBUG')) for arg in args):
            raise ValueError('Forbidden assertion/math/LTO suppression: '+entry['file'])
        record = {'file': entry['file'], 'target': target, 'optimization': opts}
        is_c = Path(entry['file']).suffix.lower() in ('.c', '.cc', '.cpp', '.cxx')
        if target in targets and is_c:
            source_file = Path(entry['file']).resolve()
            if not (source_file.is_relative_to(source_root) or source_file.is_relative_to(build.resolve())):
                raise ValueError('Project optimization scope includes an external source')
            if not opts or opts[-1] != expected:
                raise ValueError('Project optimization is not effective: '+entry['file'])
            project.append(record)
        elif (target == 'backbone.elf' and not opts and
              same_empty_elf_stub(entry, args, build, Path(home[1]), baseline)):
            empty_stubs.append(record)
        else:
            if opts != ['-Og']:
                raise ValueError('SDK/assembly optimization changed from baseline Debug: '+entry['file'])
            (assembly if target in targets else sdk).append(record)
    if not project or not sdk:
        raise ValueError('Empty project or SDK compiler-command coverage')
    elf = build/'backbone.elf'
    wrapper_verified = False
    if elf.exists():
        symbols = subprocess.check_output([nm, '-S', str(elf)], text=True)
        if not any(line.split()[-1] == 'vPortTaskWrapper' for line in symbols.splitlines() if line.split()):
            raise ValueError('Task-function wrapper missing from linked ELF')
        wrapper_verified = True
    elif require_elf:
        raise ValueError('Linked ELF is required for final qualification')
    return {'profile': manifest['profile'], 'project_flag': expected,
            'sdk_optimization': '-Og', 'sdk_config_matches_baseline': baseline is not None,
            'project_translation_units': len(project), 'sdk_translation_units': len(sdk),
            'project_assembly_units_unchanged': len(assembly),
            'empty_sdk_elf_anchors_identical_to_baseline': len(empty_stubs),
            'sdk_task_wrapper_enabled': True, 'assertion_level': 2,
            'wrapper_symbol_verified': wrapper_verified, 'physical_acceptance_proven': False}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('build', type=Path)
    p.add_argument('--baseline', type=Path)
    p.add_argument('--require-elf', action='store_true')
    p.add_argument('--nm', default='xtensa-esp32s3-elf-nm')
    p.add_argument('--output', type=Path)
    args = p.parse_args()
    try:
        result = audit(args.build, args.baseline, args.require_elf, args.nm)
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        p.exit(1, str(error)+'\n')
    text = json.dumps(result, indent=2)+'\n'
    if args.output:
        args.output.write_text(text)
    print(text, end='')

if __name__ == '__main__':
    main()
