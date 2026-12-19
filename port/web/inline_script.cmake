# The page (port/CMakeLists.txt, PORT_WASM_TARGET=web): shell.html with its
# script, tsc's JavaScript of port/web/*.ts, put in place of @PAGE_SCRIPT@
# in the order given (the files are global scripts, one after the other as
# they were in one <script>).  emcc gets the result as --shell-file.
#
#   cmake -DSHELL=shell.html -DOUT=build/shell.html -DSCRIPTS="a.js;b.js" -P inline_script.cmake
foreach(v SHELL OUT SCRIPTS)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "inline_script.cmake: -D${v}=... missing")
    endif()
endforeach()
set(js "")
foreach(f IN LISTS SCRIPTS)
    file(READ "${f}" one)
    string(APPEND js "${one}")
endforeach()
string(TOLOWER "${js}" lower)
string(FIND "${lower}" "</script" end)
if(NOT end EQUAL -1)
    message(FATAL_ERROR "inline_script.cmake: the page's script has a </script in it: it would end the <script>")
endif()
file(READ "${SHELL}" page)
set(slot "<script>\n@PAGE_SCRIPT@\n</script>")
string(FIND "${page}" "${slot}" at)
if(at EQUAL -1)
    message(FATAL_ERROR "inline_script.cmake: ${SHELL} has no <script>@PAGE_SCRIPT@</script>")
endif()
string(REPLACE "${slot}" "<script>\n${js}</script>" page "${page}")
file(WRITE "${OUT}" "${page}")
