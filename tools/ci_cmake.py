# CI only: the author's CMakeLists links a prebuilt CommonLibSSE-NG; if CI has to build CommonLib from source,
# add_commonlibsse_plugin() is not defined, so include CommonLib's helper right after add_subdirectory.
import re, sys
p = sys.argv[1]
t = open(p, encoding='utf-8').read()
if 'cmake/CommonLibSSE.cmake' not in t:
    t, n = re.subn(r'(add_subdirectory\("\$\{COMMONLIB_DIR\}"[^\n]*)', r'\1\ninclude("${COMMONLIB_DIR}/cmake/CommonLibSSE.cmake")', t, count=1)
    if n != 1:
        sys.exit('CMakeLists.txt: no encontre add_subdirectory de CommonLib')
    open(p, 'w', encoding='utf-8', newline='\n').write(t)
print('CMakeLists ok')
