include(dependencies/gsc_tool)
include(dependencies/zlib_ng)

gsc_engine(iw6_pc)

crystal_mod(
    iw6
    VERSION 0.1.0
    PRELUDE src/prelude.hpp
    EMBED embedded
    LINKS
        crystal::component
        crystal::memory
        crystal::gui_d3d11
        xsk::gsc_iw6_pc
        zlib-ng::zlib
)
