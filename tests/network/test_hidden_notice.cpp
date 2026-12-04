#include "stdafx.h"
#include "doctest.h"

#include "Engine/Object/ZzzInventory.h"
#include "Network/Server/WSclient.h"
#include "UI/Chat/IncomingFilters.h"

#include <array>
#include <cstring>

void ReceiveNotice(const BYTE* ReceiveBuffer);
extern EGameScene SceneFlag;

TEST_CASE("A hidden system notice still releases the pending item use [chat][filter]")
{
    const EGameScene previousScene = SceneFlag;
    const int previousUse = EnableUse;
    const int filter = UI::Chat::AddIncomingFilter([](UI::Chat::IncomingMessage&) { return false; });
    std::array<BYTE, sizeof(PRECEIVE_NOTICE)> packet{};
    auto* notice = reinterpret_cast<LPPRECEIVE_NOTICE>(packet.data());
    notice->Result = 1;
    std::strcpy(reinterpret_cast<char*>(notice->Notice), "refused");
    SceneFlag = MAIN_SCENE;
    EnableUse = 10;

    ReceiveNotice(packet.data());

    CHECK(EnableUse == 0);

    EnableUse = previousUse;
    SceneFlag = previousScene;
    UI::Chat::RemoveIncomingFilter(filter);
}
