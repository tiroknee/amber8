"""Cross-compile the same SDL_ttf, FreeType and HarfBuzz sources as the web build."""
from pathlib import Path
import shlex
import subprocess
import sys

target, compiler, options, ttf, ft, hb = sys.argv[1:]
output = Path(target)
output.parent.mkdir(parents=True, exist_ok=True)
ft, hb, ttf = Path(ft), Path(hb), Path(ttf)
if not (hb/'src/harfbuzz.cc').exists() or not (ft/'include/ft2build.h').exists():
    sys.exit('Run make type-ports with the local Emscripten SDK active, or set TYPE_FT and TYPE_HB to source roots.')
flags = shlex.split(options)
flags = [f for f in flags if f not in ('-MMD','-MP','-std=c++17')]
cc = shlex.split(compiler)
includes = ['-I'+str(ft/'include'), '-I'+str(hb/'src'), '-I'+str(ttf/'include'), '-iquote','build/typography']
objects = []

def compile_one(src, *extra):
    obj = output.parent / ('type-' + src.stem + '.o')
    lang = ['-x','c','-std=gnu11'] if src.suffix=='.c' else ['-std=c++17']
    subprocess.run(cc + flags + includes + lang + list(extra) + ['-c',str(src),'-o',str(obj)],check=True)
    objects.append(str(obj))

compile_one(Path('src/typography.cpp'))
for name in ('SDL_ttf','SDL_hashtable','SDL_hashtable_ttf','SDL_surface_textengine',
             'SDL_renderer_textengine','SDL_gpu_textengine'):
    compile_one(ttf/'src'/(name+'.c'),'-DTTF_USE_HARFBUZZ=1')
for name in ('autofit bdf bzip2/ftbzip2 cache/ftcache cff cid/type1cid gzip/ftgzip lzw/ftlzw '
             'pcf pfr psaux pshinter psnames raster sdf sfnt smooth svg truetype type1 type42 winfonts/winfnt').split():
    path = name if '/' in name else name+'/'+name
    compile_one(ft/'src'/(path+'.c'),'-DFT2_BUILD_LIBRARY')
for name in ('ftbase ftbitmap ftdebug ftglyph ftinit ftmm ftstroke ftsynth ftsystem fttype1 '
             'ftbbox ftbdf ftcid ftfstype ftgasp ftgxval ftotval ftpatent ftpfr ftwinfnt').split():
    compile_one(ft/'src/base'/(name+'.c'),'-DFT2_BUILD_LIBRARY')
compile_one(hb/'src/harfbuzz.cc','-DHAVE_FREETYPE','-DHAVE_PTHREAD','-DHB_NO_PRAGMA_GCC_DIAGNOSTIC_ERROR','-DHAVE_OT','-DHAVE_FALLBACK',
            '-DHAVE_FT_SET_VAR_BLEND_COORDINATES','-fno-exceptions','-fno-rtti')
ar = Path('build/toolchains/emsdk/upstream/bin/llvm-ar')
subprocess.run([str(ar) if ar.exists() else 'llvm-ar','rcs',str(output)+'.tmp',*objects],check=True)
Path(str(output)+'.tmp').replace(output)
