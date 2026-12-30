#pragma once
#include "TelevisionPrefabScene_p.hpp"

namespace DemoApp
{
    class TelevisionPrefabScene final : public TelevisionPrefabScene_p
    {
    public:
        explicit TelevisionPrefabScene(RetroFuturaGUI::Window* parentWindow) : TelevisionPrefabScene_p(parentWindow) {}

    privateSlots:
        void FillScrollTables() override;

    private:
        static constexpr uSize
            _sheetRowCount { 50 },
            _sheetColumnCount { 10 },
            _listRowCount { 30 };
    };
}