include(briques.cmake)
target_compile_definitions(cartridge PRIVATE LABS_BBD=1)
target_include_directories(cartridge PRIVATE bbd_compat)
