"""Follow native COFF relocations from a chosen root; not a linker."""

from collections import defaultdict, deque
from dataclasses import dataclass
import struct

from x64_link_symbols import describe

I386, AMD64 = 0x014c, 0x8664


@dataclass
class Symbol:
    name: str
    section: int
    value: int
    storage: int


class Object:
    def __init__(self, path):
        self.path = path
        data = path.read_bytes()
        self.data = data
        sig, section_count, version, machine = struct.unpack_from('<4H', data)
        big = (sig, section_count) == (0, 0xffff)
        self.machine = machine if big else sig
        if self.machine not in (I386, AMD64):
            raise ValueError(f'unsupported COFF machine: {path}')
        if big and version >= 2:
            section_start = 56
            section_count, symbol_start, count = struct.unpack_from('<3I', data, 44)
            record = struct.Struct('<8sIiHBB')
        elif not big and not struct.unpack_from('<H', data, 16)[0]:
            section_start = 20
            symbol_start, count = struct.unpack_from('<2I', data, 8)
            record = struct.Struct('<8sIhHBB')
        else:
            raise ValueError(f'unsupported COFF header: {path}')
        string_start = symbol_start + record.size * count
        length, = struct.unpack_from('<I', data, string_start)
        self.string_end = string_start + length
        if not section_start + section_count * 40 <= symbol_start <= string_start < self.string_end <= len(data):
            raise ValueError(f'invalid COFF tables: {path}')
        self.sections = [None]
        self.labels = {}
        self.associated = defaultdict(list)
        for i in range(section_count):
            name, _, _, _, _, relocs, _, n, _, flags = struct.unpack_from('<8s6I2HI', data, section_start + i * 40)
            name = name.rstrip(b'\0')
            if name.startswith(b'/') and name[1:].isdigit():
                name = self.string(string_start + int(name[1:]))
            self.sections.append((name, relocs, n, flags))

        self.symbols = [None] * count
        i = 0
        while i < count:
            offset = symbol_start + i * record.size
            raw, value, section, _, storage, aux = record.unpack_from(data, offset)
            if raw.startswith(b'\0\0\0\0'):
                name = self.string(string_start + struct.unpack_from('<I', raw, 4)[0])
            else:
                name = raw.rstrip(b'\0')
            self.symbols[i] = Symbol(name.decode('ascii', errors='backslashreplace'), section, value, storage)
            if 0 < section <= section_count:
                if storage == 2:
                    self.labels.setdefault(section, self.symbols[i].name)
                if storage == 3 and aux and name == self.sections[section][0]:
                    aux_start = offset + record.size
                    if data[aux_start + 14] == 5:  # IMAGE_COMDAT_SELECT_ASSOCIATIVE
                        low, = struct.unpack_from('<H', data, aux_start + 12)
                        high, = struct.unpack_from('<H', data, aux_start + 16)
                        self.associated[(high << 16) | low].append(section)
            if i + aux >= count:
                raise ValueError(f'invalid COFF aux records: {path}')
            i += 1 + aux

    def string(self, pos):
        end = self.data.find(b'\0', pos, self.string_end)
        if end < 0:
            raise ValueError(f'invalid COFF string: {self.path}')
        return self.data[pos:end]

    def label(self, section):
        return self.labels.get(section) or self.sections[section][0].decode('ascii', errors='backslashreplace')

    def references(self, section):
        _, relocs, count, flags = self.sections[section]
        if flags & 0x01000000:  # overflow: first record holds count including itself
            count, = struct.unpack_from('<I', self.data, relocs)
            count -= 1
            relocs += 10
        for offset in range(relocs, relocs + count * 10, 10):
            site, index, kind = struct.unpack_from('<IIH', self.data, offset)
            if kind:  # IMAGE_REL_{I386,AMD64}_ABSOLUTE is padding on both targets
                target = self.symbols[index]
                if target is None:
                    raise ValueError(f'relocation to a COFF aux entry: {self.path}')
                yield site, target


def startup_frontier(paths, root, unresolved, max_depth):
    """Search sections through unambiguous definitions; report stops with evidence."""
    objects = [Object(path) for path in paths]
    if len({obj.machine for obj in objects}) > 1:
        raise ValueError('startup trace cannot combine Win32 and x64 object files')
    providers = defaultdict(list)
    for i, obj in enumerate(objects):
        for symbol in obj.symbols:
            if symbol is not None and symbol.storage == 2 and (symbol.section or symbol.value):
                key = (i, symbol.section)
                group = providers[symbol.name]
                if not group or group[-1] != key:
                    group.append(key)
    roots = providers.get(root, ())
    if len(roots) != 1 or roots[0][1] <= 0:
        raise ValueError(f'{root} does not have one native root section ({len(roots)} definitions)')
    queue = deque([(roots[0], 0)])
    visited = {}
    stops = {}
    unresolved = set(unresolved)
    while queue:
        (i, section), depth = queue.popleft()
        if depth >= max_depth or visited.get((i, section), max_depth) <= depth:
            continue
        visited[i, section] = depth
        obj = objects[i]
        # Unwind, handlers and other associative COMDAT follow their parent
        # even if there is no literal relocation from the parent's code.
        for child in obj.associated.get(section, ()):
            queue.appendleft(((i, child), depth))
        for site, symbol in obj.references(section):
            if symbol.section < 0:
                continue
            if symbol.storage == 3 and symbol.section > 0:
                candidates = [(i, symbol.section)]
            elif symbol.storage in (2, 105):  # external or weak external
                candidates = providers.get(symbol.name, ())
            else:
                continue
            if len(candidates) == 1:
                next_obj, next_section = candidates[0]
                if next_section > 0:
                    queue.append(((next_obj, next_section), depth + 1))
                continue
            kind = 'multiple native providers' if candidates else 'unresolved by LINK' if symbol.name in unresolved else 'external or weak fallback'
            val = stops.setdefault(symbol.name, dict(symbol=symbol.name, depth=depth + 1, kind=kind,
                providers=[objects[j].path.name for j, _ in candidates], sites=[], site_count=0))
            val['site_count'] += 1
            if len(val['sites']) < 6:
                val['sites'].append(dict(object=obj.path.name, section=section, from_symbol=obj.label(section), offset=site))

    ordered = sorted(stops.values(), key=lambda row: (row['depth'], row['kind'], row['symbol']))
    for row in ordered:
        row['signature'] = describe(row['symbol'])
    return dict(
        root=root, depth=max_depth, visited_sections=len(visited),
        notes=[
            'Native relocation evidence, not runtime call order. Conditional paths are included.',
            'Does not model CRT initializers, SDK library traversal, dynamic dispatch, or weak-symbol fallback.',
            'Traversal stops on ambiguous providers and at the requested depth; strict LINK remains authoritative.',
        ],
        stops=ordered,
    )
