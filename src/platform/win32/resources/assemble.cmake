cmake_minimum_required(VERSION 3.20)

# Join native resource fragments in declaration order. Directory entries use
# symbolic offsets, so icon placement has no dependency on an old image layout.
if(CMAKE_ARGC LESS 5)
    message(FATAL_ERROR "Expected an output and at least one resource fragment.")
endif()
set(assembly "\t.section .rsrc,\"dr\"\n")
math(EXPR last_input "${CMAKE_ARGC} - 1")
foreach(index RANGE 4 ${last_input})
    file(READ "${CMAKE_ARGV${index}}" fragment)
    string(REGEX REPLACE "(^|\n)[ \t]*\\.section[ \t]+\\.orsrc\\$[0-9a-fA-F]+,\"dr\"[ \t]*\n"
           "\n\t.balign 4\n" fragment "${fragment}")
    if(fragment MATCHES "(^|\n)[ \t]*\\.section[ \t]")
        message(FATAL_ERROR "Unexpected resource section in ${CMAKE_ARGV${index}}")
    endif()
    string(APPEND assembly "${fragment}\n")
endforeach()
file(WRITE "${CMAKE_ARGV3}" "${assembly}")
