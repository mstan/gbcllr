# One engine entry for data-only title repositories.
set(GBCLLR_TITLE_MANIFEST "" CACHE FILEPATH "Title-owned games.json")
set(gbcllr_title_output "${CMAKE_CURRENT_BINARY_DIR}/title")
file(MAKE_DIRECTORY "${gbcllr_title_output}")
find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/native_data_registry.py"
  --cpp "${gbcllr_title_output}/native_data_registry.inc" COMMAND_ERROR_IS_FATAL ANY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/tools/native_data_registry.py")
if(GBCLLR_TITLE_MANIFEST)
  find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
  execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/title_manifest.py"
    --manifest "${GBCLLR_TITLE_MANIFEST}" --output "${gbcllr_title_output}"
    COMMAND_ERROR_IS_FATAL ANY)
  include("${gbcllr_title_output}/title.cmake")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${GBCLLR_TITLE_MANIFEST}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/title_manifest.py")
  if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options("-ffile-prefix-map=${GBCLLR_TITLE_ROOT}=title")
  endif()
else()
  file(WRITE "${gbcllr_title_output}/title_config.inc"
    "namespace { const gbcllr::TitleDefinition compiled_title{\"gbcllr\",\"Game Boy\",\"\",{}}; }\n")
endif()

function(gbcllr_stage_title target)
  if(NOT GBCLLR_TITLE_MANIFEST)
    return()
  endif()
  if(GBCLLR_TITLE_NATIVE_DATA)
    set(native_data_args)
    foreach(kind IN LISTS GBCLLR_TITLE_NATIVE_DATA)
      list(APPEND native_data_args --kind "${kind}")
    endforeach()
    add_custom_command(TARGET ${target} POST_BUILD
      COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/stage_native_data.py"
        --output "$<TARGET_FILE_DIR:${target}>/native-data" ${native_data_args}
        --target-system "${CMAKE_SYSTEM_NAME}" --target-arch "${CMAKE_SYSTEM_PROCESSOR}"
      VERBATIM)
  endif()
  list(LENGTH GBCLLR_TITLE_ASSET_SOURCES asset_count)
  math(EXPR last_asset "${asset_count}-1")
  foreach(index RANGE 0 ${last_asset})
    list(GET GBCLLR_TITLE_ASSET_SOURCES ${index} source)
    list(GET GBCLLR_TITLE_ASSET_DESTINATIONS ${index} destination)
    get_filename_component(directory "${destination}" DIRECTORY)
    add_custom_command(TARGET ${target} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${target}>/${directory}"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different "${source}" "$<TARGET_FILE_DIR:${target}>/${destination}"
      VERBATIM)
  endforeach()
endfunction()
