# Zajednicka upozorenja i sanitizeri za sve pmq ciljeve.
#
# MSVC: /W4 /WX je obavezan (CI windows-build). /utf-8 je neophodan jer komentari
# sadrze dijakritike; bez njega MSVC prijavljuje C4819, sto pod /WX obara build.

function(pmq_apply_warnings target)
    get_target_property(target_type ${target} TYPE)
    if(target_type STREQUAL "INTERFACE_LIBRARY")
        return()
    endif()

    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /permissive- /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()

    if(PMQ_SANITIZE AND NOT MSVC)
        target_compile_options(${target} PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()
endfunction()
