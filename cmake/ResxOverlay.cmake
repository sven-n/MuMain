# What the ResxGen output rule depends on for an overlay folder: its .resx files, and a list of their names. A removed
# file is no dependency any more, so only the list, rewritten when the set of files changes, makes the rule run again.
function(mu_resx_overlay_depends overlay_dir list_file output_var)
  file(GLOB files CONFIGURE_DEPENDS "${overlay_dir}/*.resx")
  list(JOIN files "
" names)
  # file(CONFIGURE) leaves the file alone when its content is the same.
  file(CONFIGURE OUTPUT "${list_file}" CONTENT "@names@
" @ONLY)
  set(${output_var} ${files} "${list_file}" PARENT_SCOPE)
endfunction()
