add_library(po3_KeywordItemDistributor SHARED
    exports.def
    src/main.cpp
    src/Cache.cpp
    src/Distribute.cpp
    src/ExclusiveGroups.cpp
    src/Hooks.cpp
    src/KeywordData.cpp
    src/LookupConfigs.cpp
    src/LookupForms.cpp
    src/RE.cpp
    src/Data/BaseFilters.cpp
    src/Data/FormData.cpp
    src/Data/ItemData.cpp
)

target_include_directories(po3_KeywordItemDistributor PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../common/RE_LE_Compat"
    "${SKSE_LE_DIR}"
    "${SKSE_LE_DIR}/common"
    "${SKSE_LE_DIR}/skse"
    "${SIMPLEINI_INCLUDE_DIR}"
)

target_link_libraries(po3_KeywordItemDistributor PRIVATE
    unordered_dense::unordered_dense
    spdlog::spdlog
    Shell32
    Ole32
)

target_compile_features(po3_KeywordItemDistributor PRIVATE cxx_std_20)
target_compile_definitions(po3_KeywordItemDistributor PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_precompile_headers(po3_KeywordItemDistributor PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include/PCH.h")
target_link_options(po3_KeywordItemDistributor PRIVATE "/DEF:${CMAKE_CURRENT_SOURCE_DIR}/exports.def")

set_target_properties(po3_KeywordItemDistributor PROPERTIES
    VcpkgApplocalDeps false
    VS_GLOBAL_VcpkgApplocalDeps false
    OUTPUT_NAME "po3_KeywordItemDistributor"
    PREFIX ""
)

configure_file(
    "${REFS_DIR}/Keyword-Item-Distributor/Skyrim/Data/SKSE/Plugins/po3_KeywordItemDistributor.ini"
    "${CMAKE_CURRENT_BINARY_DIR}/po3_KeywordItemDistributor.ini"
    COPYONLY
)
configure_file(
    "${REFS_DIR}/Keyword-Item-Distributor/LICENSE"
    "${CMAKE_CURRENT_BINARY_DIR}/LICENSE"
    COPYONLY
)
