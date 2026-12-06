idf_component_register(SRCS "main.cpp" "pollers.cpp"
     INCLUDE_DIRS ".")

# For diagnostics only.  Generate .su stack usage reports and warnings if > 256 bytes
# of stack usage, for puncover (see tools/esp-idf/puncover-idf)
target_compile_options(${COMPONENT_LIB} PRIVATE -fstack-usage)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wstack-usage=256 -Wno-error=stack-usage=)
# Keep the generated assembly (.s) next to each object
target_compile_options(${COMPONENT_LIB} PRIVATE -save-temps=obj)
# An -O2 build (CONFIG_COMPILER_OPTIMIZATION_PERF) is the inlining reference.  IRAM
# for wait/arm/loop is worth measuring after that
