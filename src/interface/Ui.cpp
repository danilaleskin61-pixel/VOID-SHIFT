// [interface]
#include "Ui.hpp"
#include <algorithm>
#include <iostream>
#include <cmath>

bool Ui::loadFont() {
    if (!font.openFromFile("C:/Windows/Fonts/arial.ttf") && !font.openFromFile("assets/fonts/font.ttf")) {
        std::cout << "Не найден шрифт (C:/Windows/Fonts/arial.ttf)\n";
        return false;
    }
    return true;
}

void Ui::begin(sf::RenderWindow& window, bool c) {
    win = &window;
    clicked = c;
    mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));   // мышь в логических координатах 1280x720
}

void Ui::text(const std::wstring& s, float x, float y, unsigned size, sf::Color c, bool center) {
    sf::Text t(font, sf::String(s), size);
    t.setFillColor(c);
    auto b = t.getLocalBounds();
    t.setOrigin({center ? b.position.x + b.size.x / 2 : 0.f, b.position.y + b.size.y / 2});
    t.setPosition({x, y});
    win->draw(t);
}

bool Ui::button(const std::wstring& s, float cx, float cy, float w) {
    sf::FloatRect r({cx - w / 2, cy - 30}, {w, 60});
    bool hov = r.contains(mouse);   // навели курсор — кнопка светлеет
    sf::RectangleShape b(r.size);
    b.setPosition(r.position);
    b.setFillColor(hov ? sf::Color(60, 110, 220, 230) : sf::Color(15, 25, 60, 210));
    b.setOutlineThickness(2);
    b.setOutlineColor(sf::Color(120, 180, 255));
    win->draw(b);
    text(s, cx, cy, 28);
    if (hov && clicked) buttonPressed = true;
    return hov && clicked;
}

bool Ui::card(Perk p, int newLevel, float cx, bool ready) {
    sf::FloatRect r({cx - 165, 200}, {330, 360});
    bool hov = ready && r.contains(mouse);
    sf::RectangleShape box(r.size);
    box.setPosition(r.position);
    box.setFillColor(hov ? sf::Color(50, 80, 170, 240) : sf::Color(15, 25, 60, 225));
    box.setOutlineThickness(hov ? 4.f : 2.f);
    box.setOutlineColor(sf::Color(170, 130, 255));
    win->draw(box);
    const PerkInfo& info = perkInfo(p);
    text(info.name, cx, 250, 32, sf::Color(210, 180, 255));
    text(L"Уровень " + std::to_wstring(newLevel) + L" из " + std::to_wstring(info.maxLevel), cx, 305, 20, sf::Color(255, 220, 90));
    // описание построчно
    std::wstring rest = info.text;
    for (float y = 370; !rest.empty(); y += 34) {
        auto cut = rest.find(L'\n');
        text(rest.substr(0, cut), cx, y, 21);
        rest = cut == std::wstring::npos ? L"" : rest.substr(cut + 1);
    }
    if (hov && clicked) buttonPressed = true;
    return hov && clicked;
}

void Ui::drawHud(const Game& g) {
    if (!g.inRun()) return;
    text(L"Жизни: " + std::to_wstring(g.lives), 20, 20, 24, sf::Color::White, false);
    text(L"Монеты: " + std::to_wstring(g.coins), 20, 50, 24, sf::Color(255, 210, 40), false);
    text(L"Оружие: " + std::to_wstring(g.wpn) + L"/8", 20, 80, 24, sf::Color(100, 230, 255), false);
    std::wstring levelName = L"Уровень " + std::to_wstring(g.level) +
        (g.endless ? std::wstring(L" (бесконечный)") : L"/" + std::to_wstring(kFinalLevel));
    text(levelName + L"  Волна " + std::to_wstring(g.wave) + L"/4", W / 2, 24, 24);
    if (g.st == State::Play && !g.banner().empty())
        text(g.banner(), W / 2, H / 2 - 60, 56, sf::Color(255, 220, 90));
    // взятые в этом забеге улучшения
    float perkY = 56;
    for (int i = 0; i < kPerkCount; i++) {
        Perk p = static_cast<Perk>(i);
        int lv = g.getPerks().level(p);
        if (lv == 0) continue;
        text(std::wstring(perkInfo(p).name) + L" " + std::to_wstring(lv), W - 200, perkY, 18, sf::Color(200, 170, 255), false);
        perkY += 26;
    }
    text(L"Счёт: " + std::to_wstring(g.score), W - 200, 24, 24);
    const auto& barrier = g.getBarrier();
    text(L"Энергия: " + std::to_wstring(static_cast<int>(std::ceil(barrier.energy()))) + L"/100",
         20, H - 80, 20, sf::Color(120, 215, 255), false);
    sf::RectangleShape energyBack({230.f, 14.f});
    energyBack.setPosition({20.f, H - 60.f});
    energyBack.setFillColor(sf::Color(15, 40, 75));
    win->draw(energyBack);
    sf::RectangleShape energyFill({230.f * barrier.energy() / Barrier::kMaxEnergy, 14.f});
    energyFill.setPosition(energyBack.getPosition());
    energyFill.setFillColor(sf::Color(40, 165, 255));
    win->draw(energyFill);
    std::wstring status;
    if (!barrier.owned()) status = L"Барьер: продаётся в магазине";
    else if (barrier.active()) status = L"Барьер ВКЛ | E — выключить";
    else if (barrier.cooldown() > 0.f)
        status = L"Барьер: КД " + std::to_wstring(static_cast<int>(std::ceil(barrier.cooldown()))) + L" сек.";
    else if (barrier.energy() <= 0.f) status = L"Нет энергии: подбирай кристаллы";
    else status = L"Барьер готов | E — включить";
    text(status, 20, H - 25, 18, sf::Color(150, 220, 255), false);
    const Shop& shop = g.getShop();
    std::wstring extra;
    if (shop.level(Item::Bomb) > 0) extra = L"Бомбы (Space): " + std::to_wstring(g.bombs) + L"   ";
    if (shop.level(Item::Dash) > 0)
        extra += g.dashReadyIn() > 0 ? L"Рывок: " + std::to_wstring(static_cast<int>(std::ceil(g.dashReadyIn()))) + L" сек."
                                     : std::wstring(L"Рывок (Shift): готов");
    text(extra, 20, H - 110, 18, sf::Color(255, 220, 150), false);
    if (g.rage > 0) text(L"ЯРОСТЬ!", W / 2, 60, 28, sf::Color(255, 80, 80));

    // полоска здоровья босса (когда он уже выехал на позицию)
    for (auto& e : g.en) if (e.boss && e.arrived) {
        sf::RectangleShape bk({600, 16}); bk.setPosition({W / 2 - 300, H - 28}); bk.setFillColor(sf::Color(60, 0, 0)); win->draw(bk);
        sf::RectangleShape fl({600 * std::max(0.f, e.hp) / e.maxhp, 16}); fl.setPosition({W / 2 - 300, H - 28});
        fl.setFillColor(sf::Color(230, 40, 60)); win->draw(fl);
        text(bossName(e.kind) + std::wstring(e.elite ? L" (усиленный)" : L""), W / 2, H - 44, 18);
    }
}

void Ui::drawScreens(Game& g, bool esc) {
    sf::RectangleShape dim({W, H});
    dim.setFillColor(sf::Color(0, 0, 0, 150));   // затемнение под окнами паузы/итогов

    if (g.st == State::Menu) {
        text(L"VOID SHIFT", W / 2, 130, 96, sf::Color(140, 200, 255));
        // с рекордом в меню появляется «Продолжить»: все кнопки сдвигаются вниз
        float y = 290.f;
        if (g.bestLevel > 0) {
            text(L"Рекорд: пройдено уровней — " + std::to_wstring(g.bestLevel) +
                 L".  Продолжить с уровня " + std::to_wstring(g.bestLevel + 1),
                 W / 2, 215, 24, sf::Color(255, 220, 90));
            if (button(L"Продолжить", W / 2, y)) {
                g.continueRun();
                return;
            }
            y += 80.f;
        }
        if (g.startLevel > 1)
            text(L"Тест: новая игра начнётся с уровня " + std::to_wstring(g.startLevel), W / 2, 245, 20,
                 sf::Color(170, 200, 220));
        if (button(g.bestLevel > 0 ? L"Новая игра" : L"Играть", W / 2, y)) {
            const int lvl = std::clamp(g.startLevel, 1, kFinalLevel);
            g.startAt(lvl, lvl - 1, lvl > 1);   // бонусы за все предыдущие уровни, как при продолжении
            return;
        }
        if (button(L"Магазин", W / 2, y + 80)) g.openShop();
        if (button(L"Настройки", W / 2, y + 160)) g.st = State::Settings;
        if (button(L"Выйти", W / 2, y + 240)) win->close();
    } else if (g.st == State::Settings) {
        text(L"Настройки", W / 2, 130, 64);
        if (button(full ? L"Полный экран: ВКЛ" : L"Полный экран: ВЫКЛ", W / 2, 290, 420)) {
            full = !full;
            fullscreenToggled = true;   // окно пересоздаст main
        }
        text(L"Для тестов: начать игру с уровня " + std::to_wstring(g.startLevel), W / 2, 350, 24);
        if (button(L"-", W / 2 - 330, 350, 70) && g.startLevel > 1) g.startLevel--;
        if (button(L"+", W / 2 + 330, 350, 70) && g.startLevel < kFinalLevel) g.startLevel++;
        text(L"WASD / стрелки — движение. Ctrl — медленно и точно.", W / 2, 410, 22, sf::Color(170, 200, 220));
        text(L"E — барьер, Shift — рывок, Space — бомба, Esc — пауза.", W / 2, 440, 22, sf::Color(170, 200, 220));
        text(L"Создатели: Алёшкин Данил, Алёшкин Илдар, Мельников Александр", W / 2, 475, 24);
        if (button(L"Назад", W / 2, 560) || esc) g.st = State::Menu;
    } else if (g.st == State::Pause) {
        win->draw(dim);
        text(L"ПАУЗА", W / 2, 200, 72);
        if (button(L"Продолжить", W / 2, 320) || esc) g.st = State::Play;
        if (button(L"В меню", W / 2, 400)) g.st = State::Menu;
    } else if (g.st == State::PerkChoice) {
        win->draw(dim);
        if (g.picksLeft() > 0)   // выбор бонусов перед стартом с рекорда
            text(L"Бонусы за пройденные уровни (осталось: " + std::to_wstring(g.picksLeft()) + L")",
                 W / 2, 90, 44, sf::Color(255, 220, 90));
        else
            text(L"Уровень " + std::to_wstring(g.level) + L" пройден!", W / 2, 90, 56, sf::Color(255, 220, 90));
        const auto offers = g.getOffers();   // копия: после выбора список очищается
        if (offers.empty()) {
            text(L"Все улучшения получены", W / 2, 300, 32);
            if (button(L"Дальше", W / 2, 420)) g.choosePerk(0);
        } else {
            text(L"Выбери улучшение на этот забег", W / 2, 155, 24, sf::Color(180, 200, 230));
            const int n = static_cast<int>(offers.size());
            for (int i = 0; i < n; i++) {
                float cx = W / 2 + (i - (n - 1) / 2.f) * 360.f;
                Perk p = offers[i];
                if (card(p, g.getPerks().level(p) + 1, cx, g.choiceReady())) { g.choosePerk(i); return; }
            }
        }
        if (button(L"В меню", W / 2, 620)) g.st = State::Menu;
    } else if (g.st == State::Victory) {
        win->draw(dim);
        text(L"ПОБЕДА!", W / 2, 200, 96, sf::Color(255, 220, 90));
        text(L"Все " + std::to_wstring(kFinalLevel) + L" уровней пройдены. Счёт: " + std::to_wstring(g.score), W / 2, 300, 30);
        if (button(L"Бесконечная игра", W / 2, 420)) g.startEndless();
        else if (button(L"В меню", W / 2, 500)) g.st = State::Menu;
    } else if (g.st == State::GameOver) {
        win->draw(dim);
        text(L"КОРАБЛЬ УНИЧТОЖЕН", W / 2, 230, 64, sf::Color(255, 90, 90));
        text(L"Счёт: " + std::to_wstring(g.score), W / 2, 300, 30);
        if (button(L"Заново", W / 2, 380)) g.restart();
        if (button(L"Магазин", W / 2, 460)) g.openShop();
        if (button(L"В меню", W / 2, 540)) g.st = State::Menu;
    } else if (g.st == State::Shop) {
        sf::RectangleShape back({W, H});
        back.setFillColor(sf::Color(0, 0, 10, 215));
        win->draw(back);
        text(L"МАГАЗИН", W / 2, 48, 48, sf::Color(140, 210, 255));
        text(L"Монеты: " + std::to_wstring(g.coins), W / 2, 96, 26, sf::Color(255, 210, 40));
        for (int i = 0; i < kItemCount; i++)    // две колонки по 6 строк
            shopRow(g, static_cast<Item>(i), 30.f + (i / 6) * 620.f, 125.f + (i % 6) * 82.f);
        text(L"Покупки остаются навсегда", W / 2, 625, 20, sf::Color(180, 190, 210));
        if (button(L"Назад", W / 2, 672) || esc) g.closeShop();
    }
}

// одна строка магазина: название, уровень, описание и кнопка с ценой
void Ui::shopRow(Game& g, Item item, float x, float y) {
    const Shop& shop = g.getShop();
    const ItemInfo& info = itemInfo(item);
    sf::RectangleShape box({600.f, 74.f});
    box.setPosition({x, y});
    box.setFillColor(sf::Color(15, 25, 60, 220));
    box.setOutlineThickness(1);
    box.setOutlineColor(sf::Color(80, 120, 200));
    win->draw(box);
    text(info.name, x + 14, y + 22, 24, sf::Color::White, false);
    text(info.text, x + 14, y + 54, 17, sf::Color(170, 195, 230), false);
    for (int i = 0; i < info.maxLevel; i++) {   // квадратики уровней
        sf::RectangleShape pip({14.f, 14.f});
        pip.setPosition({x + 275.f + i * 20.f, y + 15.f});
        pip.setFillColor(i < shop.level(item) ? sf::Color(100, 230, 150) : sf::Color(45, 55, 90));
        win->draw(pip);
    }
    const float cx = x + 510;
    if (shop.maxed(item)) text(L"МАКС", cx, y + 37, 22, sf::Color(100, 230, 150));
    else if (shop.locked(item)) text(L"Нужен барьер", cx, y + 37, 18, sf::Color(160, 160, 180));
    else if (g.coins < shop.price(item))
        text(std::to_wstring(shop.price(item)) + L" монет", cx, y + 37, 20, sf::Color(255, 150, 100));
    else if (button(std::to_wstring(shop.price(item)) + L" монет", cx, y + 37, 150.f))
        g.buy(item);
}
