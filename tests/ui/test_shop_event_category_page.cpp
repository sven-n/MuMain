// An event category of the cash shop starts on its first page (#1089).

#include "stdafx.h"

#include "doctest.h"

#include "GameShop/InGameShopSystem.h"

namespace
{
constexpr int StalePage = 3;

// The shop system with its event list selected and a page left over from the category before.
struct EventCategoryShop : CInGameShopSystem
{
    EventCategoryShop()
    {
        m_plistSelectPackage = &m_listEventPackage;
        m_iSelectedPage = StalePage;
    }
};
} // namespace

TEST_CASE("An event category without packages shows page 1 of 1 [ui][cash-shop]")
{
    EventCategoryShop shop;
    REQUIRE(shop.GetSelectPage() == StalePage);

    shop.InitEventPackage(0);

    CHECK(shop.GetSelectPage() == 1);
    CHECK(shop.GetTotalPages() == 1);
    CHECK(shop.GetSizePackageAsDisplayPackage() == 0);
}
