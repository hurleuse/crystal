crystal_library(
    gui_null
    PRELUDE <gui/prelude.hpp>
    PUBLIC crystal::gui
)

crystal_tests(
    gui_null
    PRELUDE <gui/prelude.hpp>
    LINKS crystal::gui_null
)
