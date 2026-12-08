"""Apply the native SDL 1.2 compatibility fixes and emit corresponding source changes."""
import difflib
from pathlib import Path
import sys

CHANGES = (
    ('src/video/x11/SDL_x11sym.h', 'register long *data,unsigned len',
     'register _Xconst long *data,unsigned len'),
    ('src/loadso/dlopen/SDL_sysloadso.c', 'SDL_strlcpy(&_name[1], name, len);',
     'SDL_strlcpy(&_name[1], name, len-1);'),
)

def apply(source, output):
    patch=[]
    for relative, old, new in CHANGES:
        path=Path(source)/relative
        before=path.read_text()
        if before.count(new)==1:before=before.replace(new,old,1)
        if before.count(old)!=1:raise ValueError('Unexpected SDL source: '+relative)
        after=before.replace(old,new,1)
        path.write_text(after)
        patch.extend(difflib.unified_diff(before.splitlines(True),after.splitlines(True),
                                         fromfile='a/'+relative,tofile='b/'+relative))
    Path(output).write_text(''.join(patch))

if __name__=='__main__':apply(sys.argv[1],sys.argv[2])
