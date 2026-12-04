#include "controllers/ThemeController.h"

#include <QCoreApplication>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <iostream>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    int failures = 0;
    auto check = [&](bool ok, const char *description) {
        if (!ok) {
            std::cerr << "FAIL: " << description << '\n';
            ++failures;
        }
    };

    // Role names: prefix dropped, snake_case to camelCase, only `color_*` keys.
    check(ThemeController::roleName("color_primary") == "primary", "single word");
    check(ThemeController::roleName("color_bg_app") == "bgApp", "two words");
    check(ThemeController::roleName("color_chip_animation_dark") == "chipAnimationDark", "three words");
    check(ThemeController::roleName("dev_mode").isEmpty(), "not a colour key");
    check(ThemeController::roleName("color_").isEmpty(), "empty role");

    ThemeController theme({{"color_primary", "#2d5a2d"}, {"color_bg_app", "#f4f9f4"}, {"dev_mode", "true"}});
    check(theme.value("primary").toString() == "#2d5a2d", "value read");
    check(theme.value("bgApp").toString() == "#f4f9f4", "camelCase value");
    check(!theme.contains("devMode") && !theme.contains("dev_mode"), "other keys ignored");

    // QML reads it as `Theme.primary` and the binding follows a change (a theme switch).
    QQmlEngine engine;
    engine.rootContext()->setContextProperty("Theme", &theme);
    QQmlComponent component(&engine);
    component.setData("import QtQml 2.15\nQtObject { property string c: Theme.primary }", QUrl());
    QObject *object = component.create();
    check(object != nullptr, "QML component created");
    if (object) {
        check(object->property("c").toString() == "#2d5a2d", "QML reads Theme.primary");
        theme.setColor("primary", "#112233");
        check(object->property("c").toString() == "#112233", "QML binding follows setColor");
        theme.setColor("nope", "#000000");
        check(!theme.contains("nope"), "unknown role is not created");
        delete object;
    }

    if (failures == 0) std::cout << "All theme tests passed.\n";
    return failures == 0 ? 0 : 1;
}
