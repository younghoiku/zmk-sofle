# nice!view 배터리 화면은 SpaceFn층(5)을 누르고 있을 때
zephyr_compile_definitions(NICE_VIEW_BATTERY_LAYER=5)
zephyr_include_directories(include)

if ((NOT CONFIG_ZMK_SPLIT) OR CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    target_sources_ifdef(CONFIG_ZMK_SEBEOL390 app PRIVATE src/sebeol390.c)
    target_sources_ifdef(CONFIG_ZMK_HOSTLINK app PRIVATE src/hostlink.c)
    target_sources_ifdef(CONFIG_ZMK_MOA390 app PRIVATE src/moa390.c src/moa390_core.c)
endif()
