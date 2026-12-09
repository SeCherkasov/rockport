include_guard(GLOBAL)
include(ExternalProject)

# FFmpeg is deliberately a small, bundled shared dependency. This configuration
# enables only the two retail startup-movie decoders, no programs or protocols.
# Shared linking preserves users' ability to replace the LGPL libraries.
set(NFS_MOVIE_CODEC_VERSION "8.0.1")
set(NFS_MOVIE_CODEC_SHA256 "05ee0b03119b45c0bdb4df654b96802e909e0a752f72e4fe3794f487229e5a41")
set(NFS_MOVIE_CODEC_PREFIX "" CACHE PATH "Existing minimal FFmpeg installation; empty builds the pinned source")
set(NFS_MOVIE_CODEC_SOURCE_ARCHIVE "" CACHE FILEPATH "Pinned FFmpeg source tarball for offline builds and distribution")

function(nfs_add_movie_codecs)
    if(TARGET nfs_movie_codecs)
        return()
    endif()
    if(DEFINED ENV{XDG_CACHE_HOME} AND NOT "$ENV{XDG_CACHE_HOME}" STREQUAL "")
        set(cache "$ENV{XDG_CACHE_HOME}/rockport/movie-codecs")
    elseif(CMAKE_HOST_WIN32 AND DEFINED ENV{LOCALAPPDATA})
        set(cache "$ENV{LOCALAPPDATA}/rockport/movie-codecs")
    else()
        set(cache "$ENV{HOME}/.cache/rockport/movie-codecs")
    endif()
    set(root "${cache}/${NFS_MOVIE_CODEC_VERSION}")
    set(stage "${root}/${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
    set(archive "${stage}/download/ffmpeg-${NFS_MOVIE_CODEC_VERSION}.tar.xz")
    set(source "${stage}/source")
    set(source_url "https://ffmpeg.org/releases/ffmpeg-${NFS_MOVIE_CODEC_VERSION}.tar.xz")
    if(NFS_MOVIE_CODEC_SOURCE_ARCHIVE)
        set(archive "${NFS_MOVIE_CODEC_SOURCE_ARCHIVE}")
        set(source_url "${NFS_MOVIE_CODEC_SOURCE_ARCHIVE}")
    endif()
    file(MAKE_DIRECTORY "${stage}")
    set(build_dependency FALSE)
    if(NFS_MOVIE_CODEC_PREFIX)
        if(NOT EXISTS "${archive}")
            message(FATAL_ERROR "Provide the matching FFmpeg source archive with NFS_MOVIE_CODEC_SOURCE_ARCHIVE")
        endif()
        file(SHA256 "${archive}" source_digest)
        if(NOT source_digest STREQUAL NFS_MOVIE_CODEC_SHA256)
            message(FATAL_ERROR "Unexpected SHA-256 for FFmpeg source archive: ${archive}")
        endif()
        set(prefix "${NFS_MOVIE_CODEC_PREFIX}")
    else()
        set(prefix "${stage}/install")
        set(build_dependency TRUE)
    endif()
    file(MAKE_DIRECTORY "${prefix}/include")
    set(codec_arguments
        "--prefix=${prefix}" --disable-autodetect --disable-everything
        --disable-programs --disable-doc --disable-network --disable-avformat
        --disable-avfilter --disable-avdevice --disable-swresample
        --enable-avcodec --enable-avutil --enable-swscale
        --enable-decoder=vp6,adpcm_ea_r3 --disable-x86asm
        --enable-shared --disable-static --disable-debug)
    if(WIN32)
        if(CMAKE_CROSSCOMPILING)
            find_program(movie_compiler NAMES "${CMAKE_CXX_COMPILER}" REQUIRED)
            get_filename_component(compiler_dir "${movie_compiler}" DIRECTORY)
            list(APPEND codec_arguments --target-os=mingw32 --arch=x86_64
                --enable-cross-compile "--cross-prefix=${compiler_dir}/x86_64-w64-mingw32-")
        else()
            list(APPEND codec_arguments --target-os=mingw32 --arch=x86_64)
        endif()
    endif()
    if(build_dependency)
        find_program(movie_make NAMES gmake make REQUIRED)
        find_program(movie_shell NAMES sh bash REQUIRED)
        if(WIN32)
            set(byproducts "${prefix}/lib/libavcodec.dll.a" "${prefix}/lib/libavutil.dll.a"
                "${prefix}/lib/libswscale.dll.a")
        else()
            set(byproducts "${prefix}/lib/libavcodec.so.62" "${prefix}/lib/libavutil.so.60"
                "${prefix}/lib/libswscale.so.9")
        endif()
        ExternalProject_Add(nfs_movie_codec_build
            URL "${source_url}"
            URL_HASH "SHA256=${NFS_MOVIE_CODEC_SHA256}"
            DOWNLOAD_DIR "${stage}/download" SOURCE_DIR "${source}"
            BINARY_DIR "${stage}/build" INSTALL_DIR "${prefix}"
            CONFIGURE_COMMAND "${CMAKE_COMMAND}" -E env "TMPDIR=${stage}/tmp"
                "${movie_shell}" "${source}/configure" ${codec_arguments}
            BUILD_COMMAND "${movie_make}" -j1
            INSTALL_COMMAND "${movie_make}" install
            BUILD_BYPRODUCTS ${byproducts}
            LOG_CONFIGURE TRUE LOG_BUILD TRUE LOG_INSTALL TRUE)
        file(MAKE_DIRECTORY "${stage}/tmp")
    endif()
    add_library(nfs_movie_codecs INTERFACE)
    foreach(component avcodec avutil swscale)
        if(component STREQUAL "avcodec")
            set(major 62)
        elseif(component STREQUAL "avutil")
            set(major 60)
        else()
            set(major 9)
        endif()
        add_library(nfs_${component} SHARED IMPORTED GLOBAL)
        if(WIN32)
            set(location "${prefix}/bin/${component}-${major}.dll")
            set_target_properties(nfs_${component} PROPERTIES
                IMPORTED_IMPLIB "${prefix}/lib/lib${component}.dll.a")
        else()
            set(location "${prefix}/lib/lib${component}.so.${major}")
        endif()
        set_target_properties(nfs_${component} PROPERTIES
            IMPORTED_LOCATION "${location}" INTERFACE_INCLUDE_DIRECTORIES "${prefix}/include")
        if(build_dependency)
            add_dependencies(nfs_${component} nfs_movie_codec_build)
        endif()
        target_link_libraries(nfs_movie_codecs INTERFACE nfs_${component})
    endforeach()
    # Keep the exact unmodified corresponding source with the runtime. The
    # archive contains COPYING.LGPLv2.1, LICENSE.md and copyright notices.
    install(FILES "${archive}" DESTINATION lib RENAME "ffmpeg-${NFS_MOVIE_CODEC_VERSION}.tar.xz")
    if(WIN32)
        install(FILES "${prefix}/bin/avcodec-62.dll" "${prefix}/bin/avutil-60.dll"
            "${prefix}/bin/swscale-9.dll" DESTINATION lib)
    else()
        install(DIRECTORY "${prefix}/lib/" DESTINATION lib FILES_MATCHING
            PATTERN "libavcodec.so.62*" PATTERN "libavutil.so.60*" PATTERN "libswscale.so.9*"
            PATTERN "pkgconfig" EXCLUDE PATTERN "cmake" EXCLUDE)
    endif()
endfunction()
