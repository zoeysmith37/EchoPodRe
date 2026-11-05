add_library(echo_sound STATIC autoeq.c equalizer_file.c equalizer_presets.c replay_gain.c replay_tags.c)
target_include_directories(echo_sound PUBLIC include)
target_link_libraries(echo_sound
    PUBLIC echo_core echo_dsp
    PRIVATE echo_options echo_compact
)
if(CMAKE_CROSSCOMPILING)
    set_source_files_properties(autoeq.c equalizer_file.c replay_gain.c replay_tags.c
        PROPERTIES COMPILE_OPTIONS -Os
    )
endif()
