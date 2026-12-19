"""Check PC integer/string defaults, including indexed control labels."""
import argparse
import json
from pathlib import Path
import re
import struct

from compare import Pe

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / 'tools/x64/fnv_game_values.inl'
GAME_CTOR = 0x0040c150


def extract(image):
    pe = Pe(str(image))

    def read(va, count):
        for start, _, size, offset in pe.sections:
            delta = va - pe.base - start
            if 0 <= delta and delta + count <= size:
                return pe.data[offset + delta:offset + delta + count]
        raise ValueError(f'Unmapped data at {va:08x}')

    def string(va):
        text, terminator, _ = read(va, 512).partition(b'\0')
        if not terminator:
            raise ValueError(f'Unterminated string at {va:08x}')
        return text.decode('ascii')

    result = ['// Native game settings. Verify with tools/check_game_values.py.',
              '// Original global address, key, default. Indexed strings use the address of the pointer slot.']
    names = set()
    addresses = set()

    def add(address, label, value, indexed=False):
        key = string(label)
        if (address in addresses or key.lower() in names or
                not re.fullmatch(r's\w+' if indexed else r'[si]\w+', key)):
            raise ValueError(f'Invalid or duplicate key {key!r} at {address:08x}')
        names.add(key.lower())
        addresses.add(address)
        default = json.dumps(string(value)) if key[0] == 's' else str(value)
        macro = 'FNV_GAME_INDEXED' if indexed else ('FNV_GAME_STRING' if key[0] == 's' else 'FNV_GAME_INT')
        if address == 0x011cdd78:
            macro = 'FNV_GAME_EXISTING'  # sFirstPersonSkeleton is in the startup catalog.
        result.append(f'{macro}({address:08x}, "{key}", {default})')

    units = json.loads((ROOT / 'build/units.json').read_bytes())['units']
    for unit in units:
        if unit['source'] not in ('src/generated/global_object_initializers.cpp',
                                   'src/generated/global_object_initializers2.cpp'):
            continue
        symbols = {name: int(addr, 16) for name, addr in unit['symbols'].items()}
        for fn in unit['functions']:
            match = re.fullmatch(r'\?\?__E(g_[a-f0-9]{8}|TESObjectCELL_sDefaultCellName)@@YAXXZ', fn['symbol'])
            if not match:
                continue
            va = int(fn['address'], 16)
            code = read(va, 23)
            if code[:3] != b'\x55\x8b\xec' or code[3] not in (0x6a, 0x68):
                continue
            size = 1 if code[3] == 0x6a else 4
            tail = 4 + size
            if code[tail:tail + 11:5] != b'\x68\xb9\xe8':
                continue
            target = va + tail + 15 + struct.unpack_from('<i', code, tail + 11)[0]
            if target != GAME_CTOR:
                continue
            value = int.from_bytes(code[4:tail], 'little', signed=True)
            key, address = struct.unpack_from('<IxI', code, tail + 1)
            name = match[1]
            if (name != ('TESObjectCELL_sDefaultCellName' if address == 0x011ca130 else f'g_{address:08x}')
                    or key != symbols[f'?g_{address:08x}_arg0@@3QBDB']):
                raise ValueError(f'Initializer mismatch at {va:08x}')
            add(address, key, value)
    if len(names) != 1667:
        raise ValueError(f'Found {len(names)} static game settings, expected 1667')

    # The omitted PC initializer block allocates individual settings and
    # stores their pointers in sparse arrays. Verify each call and its store.
    base = 0x00f79710
    code = read(base, 0x00f80740 - base)
    result.append('// Indexed UI labels in original initialization order.')
    for pos, op in enumerate(code[:-4]):
        if op != 0xe8 or base + pos + 5 + struct.unpack_from('<i', code, pos + 1)[0] != GAME_CTOR:
            continue
        start = pos - (13 if code[pos-3:pos-1] == b'\x8b\x4d' else 16)
        store = re.search(rb'\xc7\x45\xfc\xff\xff\xff\xff\x8b(?:[\x45\x4d\x55].|[\x85\x8d\x95].{4})'
                          rb'(?:\xa3|\x89[\x0d\x15])(.{4})', code[pos+20:pos+68], re.S)
        if not store or code[start:start+11:5] != b'\x68\x68\x8b':
            raise ValueError(f'Label initializer mismatch at {base + pos:08x}')
        dest, = struct.unpack('<I', store[1])
        value, key = struct.unpack_from('<IxI', code, start + 1)
        if dest % 4 or not 0x011d5128 <= dest <= 0x011d573c:
            raise ValueError(f'Bad pointer slot {dest:08x}')
        add(dest, key, value, indexed=True)
    if len(names) != 1667 + 285:
        raise ValueError('Unexpected number of indexed settings')
    return '\n'.join(result) + '\n'


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path)
    parser.add_argument('--print', dest='show', action='store_true')
    args = parser.parse_args()
    result = extract(args.image)
    if args.show:
        print(result, end='')
    elif result != CATALOG.read_text(encoding='ascii'):
        parser.error('Game value catalog differs from PC data')
    else:
        print('Verified 350 integer defaults, 1317 strings and 285 indexed strings.')
