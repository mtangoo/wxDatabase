file(GLOB dlls "${source_dir}/*.dll")
foreach(dll IN LISTS dlls)
    configure_file("${dll}" "${output_dir}/" COPYONLY)
endforeach()
