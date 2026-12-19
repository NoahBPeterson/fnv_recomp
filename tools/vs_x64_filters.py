"""Mirror the native Visual Studio project's file paths in Solution Explorer."""

import argparse
from pathlib import Path, PureWindowsPath
import sys
import uuid
import xml.etree.ElementTree as xml


PROJECT = Path(__file__).resolve().parents[1] / 'FalloutNV-x64.vcxproj'
NAMESPACE = 'http://schemas.microsoft.com/developer/msbuild/2003'
ITEM_TYPES = ('ClCompile', 'ClInclude', 'None')
FILTER_NAMESPACE = uuid.UUID('daa7d874-e359-42cc-8a42-4f5910c74d6c')


def project_items(project):
    """Use the actual IDE membership, including when VS has expanded wildcards."""
    root = xml.parse(project).getroot()
    items = set()
    for group in root.findall(f'{{{NAMESPACE}}}ItemGroup'):
        for item in group:
            kind = item.tag.rsplit('}', 1)[-1]
            if kind not in ITEM_TYPES:
                continue
            for pattern in (item.get('Include') or '').split(';'):
                if not pattern:
                    continue
                value = PureWindowsPath(pattern)
                if value.anchor or '..' in value.parts or '$(' in pattern:
                    raise ValueError(f'expected a repository-relative project item, got {pattern!r}')
                if any(char in pattern for char in '*?'):
                    items.update((kind, PureWindowsPath(*p.relative_to(project.parent).parts))
                                 for p in project.parent.glob(value.as_posix()) if p.is_file())
                else:
                    items.add((kind, value))
    return sorted(items, key=lambda entry: (entry[0], str(entry[1]).casefold()))


def render_filters(items):
    folders = {parent for _, path in items for parent in path.parents if parent.parts}
    root = xml.Element('Project', xmlns=NAMESPACE, ToolsVersion='4.0')
    folder_group = xml.SubElement(root, 'ItemGroup')
    for path in sorted(folders, key=lambda path: tuple(part.casefold() for part in path.parts)):
        name = str(path)
        node = xml.SubElement(folder_group, 'Filter', Include=name)
        xml.SubElement(node, 'UniqueIdentifier').text = '{' + str(uuid.uuid5(FILTER_NAMESPACE, name.casefold())).upper() + '}'
    groups = {kind: xml.SubElement(root, 'ItemGroup') for kind in ITEM_TYPES}
    for kind, path in items:
        node = xml.SubElement(groups[kind], kind, Include=str(path))
        if path.parent.parts:
            xml.SubElement(node, 'Filter').text = str(path.parent)
    xml.indent(root, space='  ')
    return xml.tostring(root, encoding='utf-8', xml_declaration=True), len(folders)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='Check the generated mappings without writing')
    args = parser.parse_args()
    items = project_items(PROJECT)
    content, folders = render_filters(items)
    destination = PROJECT.with_suffix('.vcxproj.filters')
    if args.check:
        if not destination.is_file() or destination.read_bytes().replace(b'\r\n', b'\n') != content + b'\n':
            print(f'{destination.name} is out of date. Run {Path(__file__).name} to regenerate it.', file=sys.stderr)
            return 1
    else:
        destination.write_bytes(content + b'\n')
    print(f'{destination.name}: {len(items)} project items, {folders} folders')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
