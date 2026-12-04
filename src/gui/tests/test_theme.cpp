#include "controllers/ThemeController.h"

#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <algorithm>
#include <cmath>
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

    // applyColors: a theme on top of the base, and back to the base for what it does not define.
    {
        ThemeController t({{"color_primary", "#2d5a2d"}, {"color_bg_app", "#f4f9f4"}});
        t.applyColors({{"color_primary", "#000000"}});
        check(t.value("primary").toString() == "#000000", "theme overrides");
        check(t.value("bgApp").toString() == "#f4f9f4", "undefined colour keeps the base");
        t.applyColors({});
        check(t.value("primary").toString() == "#2d5a2d", "back to the base");
        t.applyColors({{"color_unknown", "#123456"}});
        check(!t.contains("unknown"), "colour outside the configuration is ignored");
        check(!t.applyTheme("../x") && !t.applyTheme("nope"), "unknown theme rejected");
        check(t.applyTheme(ThemeController::kDefaultTheme), "classic always exists");
    }

    // Theme files: valid JSON, only colours of the configuration, valid values; the contrast of
    // the high contrast theme (text over the surfaces it sits on) is at least WCAG AA.
    QFile cfgFile(QStringLiteral(ZOWI_SOURCE_DIR "/src/config.json"));
    check(cfgFile.open(QIODevice::ReadOnly), "config.json readable");
    const QJsonObject cfg = QJsonDocument::fromJson(cfgFile.readAll()).object();
    const QStringList files = QDir(QStringLiteral(ZOWI_SOURCE_DIR "/themes")).entryList({"*.json"}, QDir::Files);
    check(files.size() >= 6, "the six shipped themes exist");
    auto luminance = [](const QColor &c) {
        auto f = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
        return 0.2126 * f(c.redF()) + 0.7152 * f(c.greenF()) + 0.0722 * f(c.blueF());
    };
    auto contrast = [&](const QString &a, const QString &b) {
        const double la = luminance(QColor(a)), lb = luminance(QColor(b));
        return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
    };
    for (const QString &name : files) {
        QFile f(QStringLiteral(ZOWI_SOURCE_DIR "/themes/") + name);
        check(f.open(QIODevice::ReadOnly), "theme readable");
        const QByteArray json = f.readAll();
        const QJsonObject root = QJsonDocument::fromJson(json).object();
        check(root.contains("colors"), qPrintable(name + ": has colors"));
        const auto colors = ThemeController::parseTheme(json);
        check(colors.size() == root.value("colors").toObject().size(), qPrintable(name + ": every entry is a colour key"));
        for (auto it = colors.constBegin(); it != colors.constEnd(); ++it) {
            check(cfg.contains(it.key()), qPrintable(name + ": " + it.key() + " is a configuration key"));
            check(QColor(it.value()).isValid() && it.value().startsWith('#'), qPrintable(name + ": " + it.key() + " is a colour"));
        }
        if (name == "classic.json") check(colors.isEmpty(), "classic is the configuration as it is");
        else if (name == "dark.json" || name == "high_contrast.json") check(colors.size() == 48, qPrintable(name + ": defines all 48 colours"));
        else check(!colors.isEmpty(), qPrintable(name + ": defines some colours"));
        if (name == "orange.json" || name == "blue.json" || name == "brown.json") {
            // Colour themes over the light base: what is not defined comes from config.json.
            auto c = [&](const char *k) { return colors.value(QString("color_") + k, cfg.value(QString("color_") + k).toString()); };
            check(contrast(c("text"), c("surface")) >= 7, qPrintable(name + ": text on surface"));
            check(contrast(c("primary"), c("bg_app")) >= 7, qPrintable(name + ": primary on background"));
            check(contrast(c("text_inverse"), c("accent")) >= 4.5, qPrintable(name + ": text on accent buttons"));
            check(contrast(c("text_inverse"), c("chip_player")) >= 4.5, qPrintable(name + ": text on player chip"));
            check(contrast(c("text_inverse"), c("primary_pressed")) >= 7, qPrintable(name + ": text on pressed primary"));
        }
        if (name == "high_contrast.json") {
            auto c = [&](const char *k) { return colors.value(QString("color_") + k); };
            check(contrast(c("text"), c("surface")) >= 7, "high contrast: text on surface");
            check(contrast(c("primary"), c("bg_app")) >= 7, "high contrast: primary on background");
            check(contrast(c("text_inverse"), c("primary")) >= 7, "high contrast: text on primary buttons");
            check(contrast(c("text_inverse"), c("accent")) >= 4.5, "high contrast: text on accent buttons");
            check(contrast(c("text_inverse"), c("danger")) >= 4.5, "high contrast: text on danger buttons");
            check(contrast(c("text_on_warning"), c("warning_text")) >= 4.5, "high contrast: text on warning");
            check(contrast(c("fg_disabled"), c("bg_disabled")) >= 4.5, "high contrast: disabled text");
        }
        if (name == "dark.json") {
            auto c = [&](const char *k) { return colors.value(QString("color_") + k); };
            check(contrast(c("text"), c("surface")) >= 4.5, "dark: text on surface");
            check(contrast(c("primary"), c("bg_app")) >= 4.5, "dark: primary on background");
            check(contrast(c("text_inverse"), c("accent")) >= 4.5, "dark: text on accent buttons");
            check(contrast(c("text_inverse"), c("danger")) >= 4.5, "dark: text on danger buttons");
        }
    }

    if (failures == 0) std::cout << "All theme tests passed.\n";
    return failures == 0 ? 0 : 1;
}
