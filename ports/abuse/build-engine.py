"""Compile the single-player engine from the pinned upstream source lists."""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import subprocess
import sys

sdk = Path(sys.argv[1]).resolve()
out = Path(sys.argv[2]).resolve()
# Optional third argument is the library directory of the pinned ES2 core.
es2 = Path(sys.argv[3]).resolve() if len(sys.argv) == 4 else None
tool = os.getenv('CROSS_COMPILE', 'arm-linux-gnueabihf-')
compiler = tool + 'g++'
sources = set()
for folder in map(Path, ['src', 'src/imlib', 'src/lisp', 'src/net']):
    listing = (folder / 'CMakeLists.txt').read_text().split('target_link_libraries')[0]
    for item in re.findall(r'[\w./-]+\.cpp\b', listing):
        path = Path(os.path.normpath(folder / item))
        if path.name != 'music.cpp':  # SDL2_mixer replaces the upstream music backend
            sources.add(path)

flags = [
    '-mcpu=cortex-a9', '-mfpu=neon', '-mfloat-abi=hard', '-std=c++17',
    '-O2', '-Wno-psabi', '-ffunction-sections', '-fdata-sections', '-fPIE',
    '-DNDEBUG', '-DNO_CHECK', '-DABUSE_NO_NETWORK', '-DHAVE_CONFIG_H',
    '-Iport', '-Isrc', '-Isrc/imlib', '-Isrc/lisp', '-Isrc/net',
    '-I' + str(sdk / 'sdl2/include'), '-I' + str(sdk / 'sdl2/include/SDL2'),
    '-include', 'port/config.h'
]


extra_link = []
if es2:
    flags += ['-Isrc/sdlport', '-Isrc/ui']
    extra_link = ['-L' + str(es2), '-Wl,-rpath-link,' + str(es2), '-l:libGLESv2.so.2']


def compile_one(path):
    obj = Path('obj') / (path.as_posix().replace('/', '_') + '.o')
    video = ['-O3', '-fno-math-errno'] if es2 and path.as_posix() == 'src/sdlport/video.cpp' else []
    subprocess.run([compiler, *flags, *video, '-c', path, '-o', obj], check=True)
    return obj


Path('obj').mkdir(exist_ok=True)
out.mkdir(parents=True, exist_ok=True)
with ThreadPoolExecutor(max_workers=int(os.getenv('JOBS', '4'))) as workers:
    objects = list(workers.map(compile_one, sorted(sources)))
exe = out / ('abuse-es2' if es2 else 'abuse-full')
subprocess.run([
    compiler, *objects, '-pie', '-Wl,--gc-sections', '-static-libstdc++', '-static-libgcc',
    '-L' + str(sdk / 'lib'), '-Wl,-rpath-link,' + str(sdk / 'lib'),
    *extra_link, '-l:libSDL2_mixer-2.0.so.0', '-l:libSDL2-2.0.so.0', '-lm', '-lpthread', '-latomic',
    '-o', exe
], check=True)
subprocess.run([tool + 'strip', exe], check=True)
print('Linked', len(objects), 'translation units into', exe)
