#!/usr/bin/env python3
"""Lists every source under GameLL/src in GameLL.vcxproj and its .filters file.

CMake picks new files up by itself; the Visual Studio project needs this after
adding or removing a .cpp or .h. Run from anywhere:  python3 tools/sync_vcxproj.py
The content test VisualStudioProjectListsEverySource fails until it is run.
"""
import glob
import os
import re

GAME = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'GameLL')


def listing(ext):
    paths = glob.glob(os.path.join(GAME, 'src', '**', '*.' + ext), recursive=True)
    rel = {os.path.relpath(p, GAME).replace('/', '\\') for p in paths}
    return sorted(rel, key=str.lower)


def load(path):
    raw = open(path, 'rb').read()
    bom = raw.startswith(b'\xef\xbb\xbf')
    text = (raw[3:] if bom else raw).decode('utf-8')
    newline = '\r\n' if '\r\n' in text else '\n'
    return bom, newline, text.replace('\r\n', '\n')


def save(path, bom, newline, text):
    open(path, 'wb').write((b'\xef\xbb\xbf' if bom else b'') + text.replace('\n', newline).encode('utf-8'))


def replace_group(text, tag, entries):
    pattern = re.compile(r'(  <ItemGroup>\n)((?:    <%s Include="[^"]+"(?: />|>\n(?:      .*\n)*?    </%s>)\n)+)(  </ItemGroup>)'
                         % (tag, tag))
    match = pattern.search(text)
    if not match:
        raise SystemExit('no <%s> group found' % tag)
    return text[:match.start(2)] + entries + text[match.end(2):]


def main():
    cpp, h = listing('cpp'), listing('h')
    project = os.path.join(GAME, 'GameLL.vcxproj')
    bom, newline, text = load(project)
    text = replace_group(text, 'ClCompile', ''.join('    <ClCompile Include="%s" />\n' % f for f in cpp))
    text = replace_group(text, 'ClInclude', ''.join('    <ClInclude Include="%s" />\n' % f for f in h))
    save(project, bom, newline, text)
    filters = project + '.filters'
    bom, newline, text = load(filters)
    text = replace_group(text, 'ClCompile', ''.join(
        '    <ClCompile Include="%s">\n      <Filter>Source Files</Filter>\n    </ClCompile>\n' % f for f in cpp))
    text = replace_group(text, 'ClInclude', ''.join(
        '    <ClInclude Include="%s">\n      <Filter>Header Files</Filter>\n    </ClInclude>\n' % f for f in h))
    save(filters, bom, newline, text)
    print('GameLL.vcxproj: %d sources, %d headers' % (len(cpp), len(h)))


if __name__ == '__main__':
    main()
