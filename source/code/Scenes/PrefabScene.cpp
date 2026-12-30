#include "PrefabScene.hpp"
#include "SampleTables.hpp"

void DemoApp::PrefabScene::FillScrollTables()
{
    SampleTables::FillSheet(_sheet._Content.Get(), _sheetRowCount, _sheetColumnCount);
    SampleTables::FillList(_list._Content.Get(), _listRowCount);
}