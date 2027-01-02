# Include dynamically loaded clients too. Import-table scanning misses them.
set(triplet_dir "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}")
set(runtime_dir "${triplet_dir}/$<$<CONFIG:Debug>:debug/>bin")
add_custom_command(TARGET ${LIB_OUTPUT_NAME} POST_BUILD
    COMMAND "${CMAKE_COMMAND}" "-Dsource_dir=${runtime_dir}"
        "-Doutput_dir=$<TARGET_FILE_DIR:${LIB_OUTPUT_NAME}>"
        -P "${CMAKE_CURRENT_LIST_DIR}/CopyDlls.cmake"
    VERBATIM)
install(DIRECTORY "${runtime_dir}/" DESTINATION "${database_runtime_dir}"
    OPTIONAL FILES_MATCHING PATTERN "*.dll" PATTERN "*/" EXCLUDE)
