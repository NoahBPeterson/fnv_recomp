"""Find source candidates for unresolved startup names; never generate aliases."""

from collections import defaultdict
import ctypes
from functools import lru_cache


@lru_cache(maxsize=1)
def undecorator():
    # Call DbgHelp serially. Suppress architecture-specific calling convention
    # and pointer qualifiers only; keep the return and parameter types.
    function = ctypes.WinDLL('dbghelp.dll').UnDecorateSymbolName
    function.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_uint, ctypes.c_uint]
    function.restype = ctypes.c_uint
    return function


def describe(symbol):
    if not symbol.startswith('?'):
        return symbol
    try:
        encoded = symbol.encode('ascii')
    except UnicodeError:
        return symbol
    result = ctypes.create_string_buffer(8192)
    flags = 0x0200 | 0x0080 | 0x0010 | 0x0002  # member, access, allocation language, MS keywords
    if undecorator()(encoded, result, len(result), flags):
        return result.value.decode('ascii', errors='replace')
    return symbol


def startup_candidates(unresolved, manifest):
    """Use the legacy symbol identities as hints, preserving all ambiguity."""
    interesting = {describe(symbol) for symbol in unresolved}
    if not interesting:
        return []
    tokens = {s.split('@', 1)[0] for s in unresolved}
    addresses = defaultdict(set)
    implementations = defaultdict(set)
    for unit in manifest['units']:
        for function in unit['functions']:
            implementations[int(function['address'], 16)].add((unit['source'], function['symbol']))
        for old_name, old_address in unit.get('symbols', {}).items():
            # The terminal name segment (before @) survives an x86-to-x64
            # decoration change. Use it to avoid demangling the whole recipe.
            if old_name.split('@', 1)[0] not in tokens:
                continue
            signature = describe(old_name)
            if signature in interesting:
                addresses[signature].add(int(old_address, 16))
    rows = []
    for symbol in unresolved:
        signature = describe(symbol)
        targets = []
        for address in sorted(addresses[signature]):
            targets.append({
                'original_address': f'0x{address:08x}',
                'recipe_functions': [
                    {'source': source, 'original_symbol': name}
                    for source, name in sorted(implementations[address])
                ],
            })
        rows.append(dict(symbol=symbol, signature=signature, recipe_targets=targets))
    return rows
