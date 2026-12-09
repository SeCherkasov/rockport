# Authored FE reflection faces remain external. This private pack is separate
# from the baseline managed cube and from the general supplemental artwork.
set(NFSMW_XBOX360_FRONTEND_DDS "" CACHE PATH "External 24 Xbox frontend cubemap DDS directory")

# Build-host tool for applying read-only UPS inputs into the generated cache.
# The caller includes this module and registers only the patches with known
# source-resource matches; no retail file is ever used as an output path.
find_program(NFSMW_HOST_CXX NAMES c++ g++ clang++ NO_CMAKE_FIND_ROOT_PATH REQUIRED)
if(CMAKE_HOST_WIN32)
    set(nfs_profile_host_suffix ".exe")
else()
    set(nfs_profile_host_suffix "")
endif()
set(nfs_profile_patch_tool
    "${CMAKE_BINARY_DIR}/host_tools/build_profile_resources${nfs_profile_host_suffix}")
add_custom_command(OUTPUT "${nfs_profile_patch_tool}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/host_tools"
    COMMAND "${NFSMW_HOST_CXX}" -std=c++17 -O2 -DNFSMW_HOST_RESOURCE_TOOL
        -I "${CMAKE_SOURCE_DIR}/src"
        "${CMAKE_SOURCE_DIR}/tools/render/build_profile_resources.cpp"
        "${CMAKE_SOURCE_DIR}/src/game/file/archives/jdlz_decoder.cpp"
        "${CMAKE_SOURCE_DIR}/src/game/file/archives/huffman_decoder.cpp"
        -o "${nfs_profile_patch_tool}"
    DEPENDS "${CMAKE_SOURCE_DIR}/tools/render/build_profile_resources.cpp"
        "${CMAKE_SOURCE_DIR}/src/game/render/lighting/xbox360_environment_format.h"
        "${CMAKE_SOURCE_DIR}/src/game/file/archives/jdlz_decoder.cpp"
        "${CMAKE_SOURCE_DIR}/src/game/file/archives/huffman_decoder.cpp"
        "${CMAKE_SOURCE_DIR}/src/game/file/archives/block_decompression.h"
        "${CMAKE_SOURCE_DIR}/src/game/file/archives/compressed_block_format.h"
    VERBATIM)
add_custom_target(nfsmw_profile_patch_tool DEPENDS "${nfs_profile_patch_tool}")


# Authored environment scripts and ASI lookup tables remain external inputs.
set(NFSMW_XBOX360_ENVIRONMENT_SCRIPT "" CACHE FILEPATH "External reset_tod_filter.nfsms")
set(NFSMW_XBOX360_ENVIRONMENT_OVERRIDES "" CACHE FILEPATH "External full Part1 nfsms including flare/particle attributes")
set(NFSMW_XBOX360_ASI_SOURCE "" CACHE FILEPATH "External X360Stuff.asi providing authored lookup tables")
set(NFSMW_XBOX360_MATERIAL_SOURCE "" CACHE FILEPATH "External AlternativeVLT lightmaterials.yml providing grassmap/treeleaves")
set(NFSMW_XBOX360_XENON_SOURCE "" CACHE FILEPATH "External NFSMW_XenonEffects.asi providing particle resource keys")
if(NFSMW_XBOX360_ENVIRONMENT_SCRIPT AND NFSMW_XBOX360_ENVIRONMENT_OVERRIDES AND NFSMW_XBOX360_ASI_SOURCE AND NFSMW_XBOX360_MATERIAL_SOURCE AND NFSMW_XBOX360_XENON_SOURCE)
    set(nfs_profile_environment_pack "${CMAKE_BINARY_DIR}/profile_resources/environment.bin")
    add_custom_command(OUTPUT "${nfs_profile_environment_pack}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/profile_resources"
        COMMAND "${nfs_profile_patch_tool}" environment
            "${NFSMW_XBOX360_ENVIRONMENT_SCRIPT}" "${NFSMW_XBOX360_ENVIRONMENT_OVERRIDES}"
            "${NFSMW_XBOX360_ASI_SOURCE}" "${NFSMW_XBOX360_MATERIAL_SOURCE}"
            "${NFSMW_XBOX360_XENON_SOURCE}"
            "${nfs_profile_environment_pack}"
        DEPENDS nfsmw_profile_patch_tool "${nfs_profile_patch_tool}" "${NFSMW_XBOX360_ENVIRONMENT_SCRIPT}"
            "${NFSMW_XBOX360_ENVIRONMENT_OVERRIDES}" "${NFSMW_XBOX360_ASI_SOURCE}"
            "${NFSMW_XBOX360_MATERIAL_SOURCE}" "${NFSMW_XBOX360_XENON_SOURCE}"
        VERBATIM)
    add_custom_target(nfsmw_xbox360_environment DEPENDS "${nfs_profile_environment_pack}")
elseif(NFSMW_XBOX360_ENVIRONMENT_SCRIPT OR NFSMW_XBOX360_ENVIRONMENT_OVERRIDES OR NFSMW_XBOX360_ASI_SOURCE OR NFSMW_XBOX360_MATERIAL_SOURCE OR NFSMW_XBOX360_XENON_SOURCE)
    message(FATAL_ERROR "Xbox environment requires reset, full Part1, X360Stuff ASI, lightmaterials.yml and XenonEffects ASI together")
endif()

# Only the generated LUT enters the runtime pack; the third-party FX stays external.
set(NFSMW_XBOX360_GAMMA_SOURCE "" CACHE FILEPATH "External PostFX.fx containing the Xbox MWGamma LUT")
if(NFSMW_XBOX360_GAMMA_SOURCE)
    set(nfs_profile_gamma_pack "${CMAKE_BINARY_DIR}/profile_resources/gamma.bin")
    add_custom_command(OUTPUT "${nfs_profile_gamma_pack}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/profile_resources"
        COMMAND "${nfs_profile_patch_tool}" gamma-lut
            "${NFSMW_XBOX360_GAMMA_SOURCE}" "${nfs_profile_gamma_pack}"
        DEPENDS nfsmw_profile_patch_tool "${nfs_profile_patch_tool}" "${NFSMW_XBOX360_GAMMA_SOURCE}"
        VERBATIM)
    add_custom_target(nfsmw_xbox360_gamma DEPENDS "${nfs_profile_gamma_pack}")
endif()

# The owner's ModData/LightMaterials gMpB files stay outside source control.
set(NFSMW_XBOX360_LIGHT_MATERIALS "" CACHE PATH "External Xbox light material gMpB directory")
if(NFSMW_XBOX360_LIGHT_MATERIALS)
    file(GLOB nfs_profile_material_inputs CONFIGURE_DEPENDS "${NFSMW_XBOX360_LIGHT_MATERIALS}/*.bin")
    set(nfs_profile_material_pack "${CMAKE_BINARY_DIR}/profile_resources/lightmaterials.bin")
    add_custom_command(OUTPUT "${nfs_profile_material_pack}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/profile_resources"
        COMMAND "${nfs_profile_patch_tool}" light-materials
            "${NFSMW_XBOX360_LIGHT_MATERIALS}" "${nfs_profile_material_pack}"
        DEPENDS nfsmw_profile_patch_tool "${nfs_profile_patch_tool}" ${nfs_profile_material_inputs}
        VERBATIM)
    add_custom_target(nfsmw_xbox360_light_materials DEPENDS "${nfs_profile_material_pack}")
endif()

# Register one patch application. Output names are relative to the build-tree
# cache and returned through output_var so profile asset commands can depend on
# the patched resource without ever writing to dist/data or full_game.
function(nfsmw_add_profile_ups_patch output_name patch input output_var)
    if(IS_ABSOLUTE "${output_name}" OR "${output_name}" MATCHES "(^|/)\.\.(/|$)")
        message(FATAL_ERROR "Profile patch output must stay inside the build cache: ${output_name}")
    endif()
    set(output "${CMAKE_BINARY_DIR}/profile_resources/cache/${output_name}")
    get_filename_component(output_directory "${output}" DIRECTORY)
    add_custom_command(OUTPUT "${output}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${output_directory}"
        COMMAND "${nfs_profile_patch_tool}" apply "${patch}" "${input}" "${output}"
        DEPENDS nfsmw_profile_patch_tool "${nfs_profile_patch_tool}" "${patch}" "${input}"
        VERBATIM)
    set(${output_var} "${output}" PARENT_SCOPE)
endfunction()

# Build the validated private Xbox geometry/name overlay from a separately
# supplied bundle. Neither input is modified or copied into source control.
set(NFSMW_XBOX360_GEOMETRY_BUNDLE "" CACHE FILEPATH
    "External Xbox 360 STREAML2RA.BUN used to generate geometry.delta")
if(NFSMW_XBOX360_GEOMETRY_BUNDLE)
    set(nfs_profile_geometry_delta
        "${CMAKE_BINARY_DIR}/profile_resources/geometry.delta")
    add_custom_command(OUTPUT "${nfs_profile_geometry_delta}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory
            "${CMAKE_BINARY_DIR}/profile_resources"
        COMMAND "${nfs_profile_patch_tool}" geometry-diff
            "${CMAKE_SOURCE_DIR}/dist/data/TRACKS/STREAML2RA.BUN"
            "${NFSMW_XBOX360_GEOMETRY_BUNDLE}"
            "${nfs_profile_geometry_delta}"
        DEPENDS nfsmw_profile_patch_tool "${nfs_profile_patch_tool}"
            "${CMAKE_SOURCE_DIR}/dist/data/TRACKS/STREAML2RA.BUN"
            "${NFSMW_XBOX360_GEOMETRY_BUNDLE}"
        VERBATIM)
    add_custom_target(nfsmw_xbox360_geometry_delta
        DEPENDS "${nfs_profile_geometry_delta}")
endif()

# Supplemental DDS remain external assets. Their private keys and overlay map
# are emitted together; this tool never replaces a retail pack in place.
set(nfs_profile_texture_tool
    "${CMAKE_BINARY_DIR}/host_tools/build_profile_textures${nfs_profile_host_suffix}")
add_custom_command(OUTPUT "${nfs_profile_texture_tool}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/host_tools"
    COMMAND "${NFSMW_HOST_CXX}" -std=c++17 -O2
        "${CMAKE_SOURCE_DIR}/tools/render/build_profile_textures.cpp"
        -o "${nfs_profile_texture_tool}"
    DEPENDS "${CMAKE_SOURCE_DIR}/tools/render/build_profile_textures.cpp"
        "${CMAKE_SOURCE_DIR}/tools/render/texture_pack_builder.h"
    VERBATIM)
add_custom_target(nfsmw_profile_texture_tool DEPENDS "${nfs_profile_texture_tool}")
# Preserve the external companion TPK's atlas flags, blending metadata and mips.
set(NFSMW_XBOX360_XENON_TEXTURES "" CACHE FILEPATH "External XenonEffects.tpk particle atlas")
if(NFSMW_XBOX360_XENON_TEXTURES)
    set(nfs_xenon_tpk "${CMAKE_BINARY_DIR}/profile_resources/XBOX360_XENON.TPK")
    set(nfs_xenon_map "${CMAKE_BINARY_DIR}/profile_resources/XBOX360_XENON.json")
    add_custom_command(OUTPUT "${nfs_xenon_tpk}" "${nfs_xenon_map}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/profile_resources"
        COMMAND "${nfs_profile_texture_tool}" xenon "${NFSMW_XBOX360_XENON_TEXTURES}"
            "${nfs_xenon_tpk}" "${nfs_xenon_map}"
        DEPENDS nfsmw_profile_texture_tool "${nfs_profile_texture_tool}"
            "${NFSMW_XBOX360_XENON_TEXTURES}"
        VERBATIM)
    add_custom_target(nfsmw_xbox360_xenon_textures DEPENDS "${nfs_xenon_tpk}" "${nfs_xenon_map}")
endif()
# Derived policy metadata, never the authored TexWizard document. The external
# TSV supplies source/replacement/role; no asset-key allowlist lives in C++.
set(NFSMW_XBOX360_TEXTURE_ROLE_SOURCE "" CACHE FILEPATH "External source replacement role TSV for TexWizard shader resources")
if(NFSMW_XBOX360_TEXTURE_ROLE_SOURCE)
    set(nfs_profile_texture_roles "${CMAKE_BINARY_DIR}/profile_resources/shader-resources.json")
    add_custom_command(OUTPUT "${nfs_profile_texture_roles}"
        COMMAND "${nfs_profile_texture_tool}" mappings
            "${NFSMW_XBOX360_TEXTURE_ROLE_SOURCE}" "${nfs_profile_texture_roles}"
        DEPENDS nfsmw_profile_texture_tool "${nfs_profile_texture_tool}"
            "${NFSMW_XBOX360_TEXTURE_ROLE_SOURCE}"
        VERBATIM)
    add_custom_target(nfsmw_xbox360_texture_roles DEPENDS "${nfs_profile_texture_roles}")
endif()
if(NFSMW_XBOX360_FRONTEND_DDS)
    file(GLOB nfs_frontend_dds CONFIGURE_DEPENDS "${NFSMW_XBOX360_FRONTEND_DDS}/*.dds")
    set(nfs_frontend_tpk "${CMAKE_BINARY_DIR}/profile_resources/XBOX360_FRONTEND.TPK")
    set(nfs_frontend_map "${CMAKE_BINARY_DIR}/profile_resources/XBOX360_FRONTEND.json")
    add_custom_command(OUTPUT "${nfs_frontend_tpk}" "${nfs_frontend_map}"
        COMMAND "${nfs_profile_texture_tool}" frontend "${NFSMW_XBOX360_FRONTEND_DDS}"
            "${nfs_frontend_tpk}" "${nfs_frontend_map}"
        DEPENDS nfsmw_profile_texture_tool "${nfs_profile_texture_tool}" ${nfs_frontend_dds}
        VERBATIM)
    add_custom_target(nfsmw_xbox360_frontend_textures
        DEPENDS "${nfs_frontend_tpk}" "${nfs_frontend_map}")
endif()
set(NFSMW_XBOX360_SUPPLEMENTAL_DDS "" CACHE PATH "External supplemental Xbox DDS directory")
set(NFSMW_XBOX360_STOCK_INGAME_TEXTURES "${CMAKE_SOURCE_DIR}/dist/data/GLOBAL/InGameA.bun"
    CACHE FILEPATH "Stock InGameA bundle providing the private Xbox RVM_MASK copy")
if(NFSMW_XBOX360_SUPPLEMENTAL_DDS)
    file(GLOB_RECURSE nfs_supplemental_dds CONFIGURE_DEPENDS
        "${NFSMW_XBOX360_SUPPLEMENTAL_DDS}/*.dds")
    if(NOT nfs_supplemental_dds)
        message(FATAL_ERROR "No supplemental DDS in ${NFSMW_XBOX360_SUPPLEMENTAL_DDS}")
    endif()
    set(nfs_supplemental_tpk "${CMAKE_BINARY_DIR}/profile_resources/XBOX360_SUPPLEMENTAL.TPK")
    set(nfs_supplemental_map "${CMAKE_BINARY_DIR}/profile_resources/XBOX360_SUPPLEMENTAL.json")
    add_custom_command(OUTPUT "${nfs_supplemental_tpk}" "${nfs_supplemental_map}"
        COMMAND "${nfs_profile_texture_tool}" "${NFSMW_XBOX360_SUPPLEMENTAL_DDS}"
            "${nfs_supplemental_tpk}" "${nfs_supplemental_map}" "${NFSMW_XBOX360_STOCK_INGAME_TEXTURES}"
        DEPENDS nfsmw_profile_texture_tool "${nfs_profile_texture_tool}"
            ${nfs_supplemental_dds} "${NFSMW_XBOX360_STOCK_INGAME_TEXTURES}"
        VERBATIM)
    add_custom_target(nfsmw_xbox360_supplemental_textures
        DEPENDS "${nfs_supplemental_tpk}" "${nfs_supplemental_map}")
endif()
