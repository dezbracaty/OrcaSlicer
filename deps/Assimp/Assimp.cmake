# Match the v2.5.3 importer set and the standalone library's fetch cache.
set(_assimp_version 5.4.3)
string(REGEX MATCH "^[0-9]+\\.[0-9]+" _assimp_version_series "${_assimp_version}")
set(_assimp_cache "${CMAKE_FETCH_CACHE}/assimp-v${_assimp_version}")
set(_assimp_install "${_assimp_cache}/${FETCH_CACHE_ARCH}/install-${CMAKE_BUILD_TYPE}")
set(_assimp_build "${_assimp_cache}/${FETCH_CACHE_ARCH}/build-${CMAKE_BUILD_TYPE}")
set(_assimp_source "${_assimp_cache}/assimp-${_assimp_version}")

if(NOT EXISTS "${_assimp_install}/lib/cmake/assimp-${_assimp_version_series}/assimpConfig.cmake")
    if(NOT EXISTS "${_assimp_source}/CMakeLists.txt")
        file(MAKE_DIRECTORY "${_assimp_cache}")
        set(_assimp_archive "${_assimp_cache}/assimp-${_assimp_version}.tar.gz")
        geoplatform_download("https://github.com/assimp/assimp/archive/refs/tags/v${_assimp_version}.tar.gz"
            "${_assimp_archive}"
            EXPECTED_HASH "SHA256=66dfbaee288f2bc43172440a55d0235dfc7bf885dda6435c038e8000e79582cb"
            STATUS _assimp_download_status)
        list(GET _assimp_download_status 0 _assimp_download_result)
        if(NOT _assimp_download_result EQUAL 0)
            message(FATAL_ERROR "Assimp download failed: ${_assimp_download_status}")
        endif()
        execute_process(COMMAND "${CMAKE_COMMAND}" -E tar xf "${_assimp_archive}"
            WORKING_DIRECTORY "${_assimp_cache}" COMMAND_ERROR_IS_FATAL ANY)
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${_assimp_source}" -B "${_assimp_build}"
        ${FETCH_DEPS_FORWARD_ARGS}
        "-DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}"
        "-DCMAKE_INSTALL_PREFIX=${_assimp_install}"
        "-DZLIB_ROOT=${ZLIB_ROOT}"
        -DBUILD_SHARED_LIBS=OFF -DCMAKE_POSITION_INDEPENDENT_CODE=ON
        -DASSIMP_BUILD_ZLIB=OFF -DASSIMP_BUILD_MINIZIP=ON -DUNZIP_FOUND=FALSE
        -DASSIMP_BUILD_FRAMEWORK=OFF
        -DASSIMP_NO_EXPORT=ON -DASSIMP_BUILD_USE_CCACHE=OFF
        -DASSIMP_BUILD_TESTS=OFF -DASSIMP_BUILD_SAMPLES=OFF -DASSIMP_BUILD_ASSIMP_TOOLS=OFF
        -DASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT=OFF
        -DASSIMP_BUILD_GLTF_IMPORTER=ON -DASSIMP_BUILD_OBJ_IMPORTER=ON -DASSIMP_BUILD_FBX_IMPORTER=ON
        -DASSIMP_INSTALL_PDB=OFF -DASSIMP_WARNINGS_AS_ERRORS=OFF -DBUILD_WITH_STATIC_CRT=OFF
        COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND "${CMAKE_COMMAND}" --build "${_assimp_build}" --target install
        --config "${CMAKE_BUILD_TYPE}" --parallel 6 COMMAND_ERROR_IS_FATAL ANY)
endif()

list(PREPEND CMAKE_PREFIX_PATH "${_assimp_install}")
