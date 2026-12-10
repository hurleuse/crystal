#include <memory>
#include <utility>
#include <windows.h>

#include "gui/host/d3d11.hpp"

namespace crystal::gui::host {
    std::unique_ptr<Surface> surface(const Api api, HWND window, const bool software) {
        switch (api) {
            case Api::d3d11:
                return std::make_unique<Direct3D11>(window, software);
        }

        std::unreachable();
    }
}
