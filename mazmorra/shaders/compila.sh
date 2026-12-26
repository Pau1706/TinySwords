#!/bin/sh
# compila.sh <glslcompiler.elf>: genera src/mundo_gsh.h
cd "$(dirname "$0")" && "$1" -vs mundo.vert -ps mundo.frag -o /tmp/mundo.gsh && python3 - <<'P'
b=open('/tmp/mundo.gsh','rb').read()
open('../src/mundo_gsh.h','w').write('// Generado de shaders/mundo.* con CafeGLSL\nstatic const unsigned char MUNDO_GSH[] __attribute__((aligned(256)))={%s};\n'%','.join(map(str,b)))
P
