"""Verify the checked-in native float settings against a local PC image."""
import argparse
import json
from pathlib import Path
import re
import struct
from compare import Pe

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / 'tools/x64/fnv_game_floats.inl'


def extract(image):
    pe = Pe(str(image))

    def data(address, count):
        for start, _, size, offset in pe.sections:
            delta = address - pe.base - start
            if 0 <= delta and delta + count <= size:
                return pe.data[offset + delta:offset + delta + count]
        raise ValueError(f'Unmapped data at {address:08x}')

    units = json.loads((ROOT / 'build/units.json').read_bytes())['units']
    unit = next(t for t in units if t['source'] == 'src/generated/setting_float_initializers.cpp')
    symbols = {name: int(addr, 16) for name, addr in unit['symbols'].items()}
    catalog = (ROOT / 'tools/x64/fnv_settings_catalog.inl').read_text(encoding='ascii')
    shared = {int(a, 16): (k, struct.pack('<f', float(v))) for a, k, v in re.findall(
        r'FNV_SETTING\((\w+), Game, "(f\w+)", ([0-9.eE+-]+)f\)', catalog)}
    lines = ['// PC GameSettingCollection floats. Verify with tools/check_game_floats.py.',
             '// Source ID, original object address, key, exact binary32 default.',
             '// Shared rows use the startup catalog object, not a second instance.']
    seen = set()
    destinations = set()
    # Confirm all namespace/linkage variants are the same physical constants.
    for entry in units:
        for symbol, va in entry.get('symbols', {}).items():
            match = re.search(r'runtimeFloatSettingDefault(\d+)', symbol)
            if match and int(va, 16) != symbols[f'?runtimeFloatSettingDefault{match[1]}@@3MB']:
                raise ValueError(f'Conflicting constant address for {symbol}')

    def add(dest, key, bits):
        text = data(key, 80).split(b'\0')[0].decode('ascii')
        if not re.fullmatch(r'f\w+', text) or text.lower() in seen or dest in destinations:
            raise ValueError(f'Invalid or duplicate key: {text}')
        destinations.add(dest)
        seen.add(text.lower())
        if dest in shared and shared[dest] != (text, bits):
            raise ValueError(f'Conflicting startup setting {text}')
        i = len(seen)
        macro = 'FNV_SHARED_FLOAT' if dest in shared else 'FNV_GAME_FLOAT'
        number = struct.unpack('<f', bits)[0].hex()
        lines.append(f'{macro}({i}, {dest:08x}, "{text}", {number}f)')

    for i, fn in enumerate((f for f in unit['functions'] if f['symbol'].startswith('??__E')), 1):
        name = {78: 'Sky_fDaytimeColorExtension', 830: 'fMoveRunMult'}.get(i, f'originalRuntimeFloatSetting{i}')
        address = int(fn['address'], 16)
        code = data(address, 43)
        value = symbols[f'?runtimeFloatSettingDefault{i}@@3MB']
        key = symbols[f'?runtimeFloatSettingKey{i}@@3QBDB']
        dest = symbols[f'?{name}@@3V?$SettingT@VGameSettingCollection@@@@A']
        if (fn['symbol'] != f'??__E{name}@@YAXXZ' or
                code[:24] != b'\x55\x8b\xec\x51\xd9\x05' + struct.pack('<I', value)
                + b'\xd9\x1c\x24\x68' + struct.pack('<I', key) + b'\xb9' + struct.pack('<I', dest) + b'\xe8'
                or address + 28 + struct.unpack_from('<i', code, 24)[0] != 0x0040e0b0):
            raise ValueError(f'Initializer mismatch: {name} at {address:08x}')
        add(dest, key, data(value, 4))
    if len(seen) != 1308:
        raise ValueError('Unexpected number of game float settings')

    # MSVC uses fldz/fld1 for exact +0 and +1, so these have no
    # runtimeFloatSettingDefault symbol. They live in a separate unit.
    unit = next(t for t in units if t['source'] == 'src/generated/global_object_initializers.cpp')
    symbols = {name: int(addr, 16) for name, addr in unit['symbols'].items()}
    lines.append('// Additional 0040e0b0 calls with fldz / fld1 instead of a float literal.')
    for fn in unit['functions']:
        match = re.fullmatch(r'\?\?__Eg_([a-f0-9]{8})@@YAXXZ', fn['symbol'])
        if not match:
            continue
        name = 'g_' + match[1]
        dest = symbols.get(f'?{name}@@3VGlobalObject_0040e0b0@@A')
        if dest is None:
            continue
        key = symbols[f'?{name}_arg0@@3QBDB']
        address = int(fn['address'], 16)
        code = data(address, 24)
        if (dest != int(match[1], 16) or code[5] not in (0xee, 0xe8) or
                code[:5] != b'\x55\x8b\xec\x51\xd9' or
                code[6:20] != b'\xd9\x1c\x24\x68' + struct.pack('<I', key) + b'\xb9' + struct.pack('<I', dest) + b'\xe8'
                or address + 24 + struct.unpack_from('<i', code, 20)[0] != 0x0040e0b0):
            raise ValueError(f'Initializer mismatch: {name} at {address:08x}')
        add(dest, key, struct.pack('<f', 1.0 if code[5] == 0xe8 else 0.0))
    if len(seen) != 1786:
        raise ValueError('Unexpected number of game float settings')
    return '\n'.join(lines) + '\n'


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path)
    parser.add_argument('--print', dest='show', action='store_true')
    args = parser.parse_args()
    result = extract(args.image)
    if args.show:
        print(result, end='')
    elif result != CATALOG.read_text(encoding='ascii'):
        parser.error('Game float catalog differs from PC data')
    else:
        print('Verified 1786 game float keys, destinations and binary32 defaults.')
