# Collect all application C source files.
FILE(GLOB_RECURSE app_sources
    "${CMAKE_CURRENT_LIST_DIR}/*.c"
)

# Register application sources.
idf_component_register(
    SRCS ${app_sources}
    INCLUDE_DIRS "."
)