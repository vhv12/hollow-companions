#!/usr/bin/env python3
"""Build a freestanding Windows x64 executable with GCC and GNU PE ld on Linux."""

import re
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
SRC = ROOT / 'src'
BUILD = ROOT / 'build'
IMPORTS = ('Kernel32', 'User32', 'Gdi32', 'Advapi32')


def run(*args):
    subprocess.run(args, cwd=ROOT, check=True)


def import_libraries():
    declarations = (SRC / 'win32.h').read_text(encoding='utf-8')
    heading = r'/\* Kernel32 \*/(.*?)/\* User32 \*/(.*?)/\* Gdi32 and Advapi32 \*/(.*?)\n#endif'
    kernel, user, graphics_and_registry = re.search(heading, declarations, re.DOTALL).groups()
    function = r'WINAPI\s+(\w+)\('
    graphics = re.findall(function, graphics_and_registry)
    groups = (re.findall(function, kernel), re.findall(function, user),
              [name for name in graphics if not name.startswith('Reg')],
              [name for name in graphics if name.startswith('Reg')])
    libraries = []
    for dll, names in zip(IMPORTS, groups):
        definition = BUILD / f'{dll}.def'
        definition.write_text(f'LIBRARY {dll}.dll\nEXPORTS\n' + '\n'.join(names) + '\n', encoding='ascii')
        lib = BUILD / f'{dll}.a'
        # GNU ld writes normal import thunks from the definition. The dummy
        # DLL is only a build product and is never shipped or loaded.
        exports = [f'--defsym={name}=0x1000' for name in names]
        run('ld', '-m', 'i386pep', '--dll', '--out-implib', lib, *exports,
            '-o', BUILD / f'{dll}.stub.dll', definition)
        libraries.append(lib)
    return libraries


def resource_object(ico, manifest, output):
    """Write the standard three-level PE resource directory as a COFF object."""
    icon = ico.read_bytes()
    _, _, count = struct.unpack_from('<HHH', icon)
    group = bytearray(icon[:6])
    icons = {}
    for index in range(count):
        offset = 6 + index * 16
        length, start = struct.unpack_from('<II', icon, offset + 8)
        resource_id = index + 1
        icons[resource_id] = icon[start:start + length]
        group.extend(icon[offset:offset + 12] + struct.pack('<H', resource_id))
    sources = {3: icons, 14: {1: group}, 24: {1: manifest.read_bytes()}}

    content = bytearray()
    relocations = []

    def reserve(amount):
        start = len(content)
        content.extend(b'\0' * amount)
        return start

    def directory(items):
        start = reserve(16 + len(items) * 8)
        struct.pack_into('<H', content, start + 14, len(items))
        for index, (tag, data) in enumerate(sorted(items.items())):
            if isinstance(data, dict):
                address = 0x80000000 | directory(data)
            else:
                address = reserve(16)
                data_offset = reserve(len(data))
                content[data_offset:data_offset + len(data)] = data
                reserve(-len(content) % 4)
                struct.pack_into('<II', content, address, data_offset, len(data))
                relocations.append(struct.pack('<IIH', address, 0, 3))  # ADDR32NB against .rsrc
            struct.pack_into('<II', content, start + 16 + index * 8, tag, address)
        return start

    directory({kind: {name: {1033: data} for name, data in entries.items()} for kind, entries in sources.items()})
    relocation_data = b''.join(relocations)
    symbol_offset = 60 + len(content) + len(relocation_data)
    coff_header = struct.pack('<HHIIIHH', 0x8664, 1, 0, symbol_offset, 1, 0, 0)
    section = struct.pack('<8sIIIIIIHHI', b'.rsrc', 0, 0, len(content), 60, 60 + len(content), 0,
                          len(relocations), 0, 0x40300040)
    symbol = struct.pack('<8sIhHBB', b'.rsrc', 0, 1, 0, 3, 0)
    output.write_bytes(coff_header + section + content + relocation_data + symbol + struct.pack('<I', 4))


def main():
    BUILD.mkdir(exist_ok=True)
    run(sys.executable, ROOT / 'art/draw_windows.py', BUILD / 'windows_sprites.h', BUILD / 'Miso-preview.png', BUILD / 'Miso.ico')
    objects = []
    for name in ('main', 'reactions', 'render'):
        target = BUILD / f'{name}.o'
        run('gcc', '-c', '-DMISO_WINDOWS', '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror', '-mabi=ms', '-maccumulate-outgoing-args',
            '-ffreestanding', '-fshort-wchar', '-fpie', '-fno-stack-protector', '-fno-asynchronous-unwind-tables',
            '-fno-ident', '-fcf-protection=none', '-fno-tree-loop-distribute-patterns', '-I', BUILD, SRC / f'{name}.c', '-o', target)
        objects.append(target)
    resources = BUILD / 'resources.o'
    resource_object(BUILD / 'Miso.ico', SRC / 'Miso.manifest', resources)
    run('ld', '-m', 'i386pep', '--subsystem', 'windows', '--entry', 'MisoEntry', '--major-subsystem-version', '10',
        '--minor-subsystem-version', '0', '--dynamicbase', '--nxcompat',
        '--high-entropy-va', '--no-insert-timestamp', '--strip-all', '-o', BUILD / 'Miso.exe',
        *objects, resources, *import_libraries())


if __name__ == '__main__':
    if sys.argv[1:] in (['companions'], ['ghost']):
        run(sys.executable, ROOT / 'windows/ghost/build.py')
    else:
        main()
