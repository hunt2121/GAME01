#pragma once
// Усі речі гри в одній таблиці.
enum Item { Nothing, Can, Hoe, Axe, Scythe, Seeds, Pumpkin, Bread, Potion, Lantern, Sword, Greatsword, Dagger, Spear, Hammer, Bow, Mushroom, Wood, Stone, ITEM_KINDS };
struct ItemInfo {
    const char* icon; float k;      // іконка й масштаб у комірці пояса
    const char* name;
    const char* text[3];
    bool stack;                     // чи складається купкою
    int weapon;                     // номер у таблиці зброї або -1
    const char* use;                // головна дія в сумці або nullptr
};
inline const ItemInfo& info(int i) {
    static const ItemInfo T[ITEM_KINDS] = {
        {"", 0, "", {"", "", ""}, false, -1, nullptr},
        {"liika", .72f, "Лійка", {"Полита рослина", "підростає.", ""}, false, -1, nullptr},
        {"motyka", .68f, "Мотика", {"Скопує грядку,", "що заросла бур’яном.", ""}, false, -1, nullptr},
        {"sokyra", .68f, "Сокира", {"Б’є сильно й близько.", "З дерев дає дрова.", ""}, false, 3, nullptr},
        {"kosa", .66f, "Коса", {"Широкий замах:", "зачіпає всіх", "перед тобою."}, false, 4, nullptr},
        {"nasinnia", .70f, "Насіння", {"Гарбузове. Посій", "у скопану грядку", "й полий."}, true, -1, nullptr},
        {"harbuz", .72f, "Гарбуз", {"Важкий і солодкий.", "Лікує два серця.", ""}, true, -1, "З’їсти"},
        {"khlib", .70f, "Хліб", {"Черствий, але свій.", "Лікує одне серце.", ""}, true, -1, "З’їсти"},
        {"zillia", .70f, "Зілля", {"Гірке й тепле.", "Повертає всі серця.", ""}, true, -1, "Випити"},
        {"likhtar", .70f, "Ліхтар", {"Візьми в руку", "й натисни: уночі", "світитиме далі."}, false, -1, nullptr},
        {"mech", .74f, "Меч", {"Швидкий і надійний.", "", ""}, false, 0, nullptr},
        {"dvoruchnyi", .64f, "Дворучний меч", {"Повільний,", "але б’є далеко", "й боляче."}, false, 1, nullptr},
        {"kyndzhal", .80f, "Кинджал", {"Два порізи поспіль,", "сил майже не бере.", ""}, false, 2, nullptr},
        {"spys", .68f, "Спис", {"Найдовший удар,", "але вузький.", ""}, false, 5, nullptr},
        {"molot", .66f, "Молот", {"Відкидає ворога.", "З каменів дає камінь.", ""}, false, 6, nullptr},
        {"luk", .66f, "Лук", {"Б’є здалеку", "туди, куди дивишся.", ""}, false, 7, nullptr},
        {"hryb", .66f, "Гриб", {"Росте біля старих", "дерев. Лікує", "одне серце."}, true, -1, "З’їсти"},
        {"drova", .66f, "Дрова", {"Згодяться", "для будівництва.", ""}, true, -1, nullptr},
        {"kamin", .66f, "Камінь", {"Згодиться", "для будівництва.", ""}, true, -1, nullptr},
    };
    return T[i >= 0 && i < ITEM_KINDS ? i : 0];
}
struct Stack { int item = Nothing, n = 0; bool empty() const { return item == Nothing || n <= 0; } };
