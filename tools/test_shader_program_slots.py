"""Check the actual Win32 shader-program vtables, not just the C++ header."""
import argparse
from pathlib import Path

from x64_frontier import I386, Object


def check_programs(obj):
    if obj.machine != I386:
        raise ValueError('Expected a Win32 program object')
    # PC 010ef87c (vertex), 010ef7d4 (pixel). Both inherit slots 18..28.
    common = {
        18: 'GetNumberOfVariables', 19: 'GetVariableName', 20: 'GetName',
        21: 'SetName', 22: 'GetProgramProfile', 23: 'SetShaderProfile',
        24: 'GetCodeSize', 25: 'GetCode', 26: 'SetProgramCode',
        27: 'GetCreator', 28: 'SetCreator',
        29: 'SetShaderConstant', 30: 'SetShaderConstantArray',
    }
    for cls, extra in (
        ('NiD3DShaderProgram', {}),
        ('NiD3DPixelShader', {31: 'GetD3DPixelShader'}),
        ('NiD3DVertexShader', {31: 'GetShaderUsage', 33: 'GetVertexShaderHandle', 37: 'UsesSoftwareVP'}),
    ):
        table, = (s for s in obj.symbols if s and s.name == f'??_7{cls}@@6B@' and s.section > 0)
        members = {offset - table.value: target.name for offset, target in obj.references(table.section)}
        for index, name in {**common, **extra}.items():
            member = members.get(4 * index, '')
            owner = 'NiD3DShaderProgram' if index < 29 else cls
            if not member.startswith(f'?{name}@{owner}@@'):
                raise AssertionError(f'{cls} slot {index}: expected {owner}::{name}, got {member!r}')
    print('PASS Win32 program tables: indexed name, program name, constants, usage and device handles')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('object', type=Path, help='Compiled nid3dvertexshader_h_unit.obj')
    check_programs(Object(parser.parse_args().object))
