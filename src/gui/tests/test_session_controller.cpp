#include "controllers/SessionController.h"

#include <QTemporaryDir>
#include <iostream>

int main()
{
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    const QByteArray path = dir.path().toUtf8();
    qputenv("HOME", path);
    qputenv("XDG_CONFIG_HOME", path);
    qputenv("APPDATA", path);

    zowi::SessionStore seed("ZowiDesktop", "ZowiApp");
    seed.setString("activeZowiName", "OldName");
    seed.setInt("activeBattery", 0);
    seed.setBool("activeFlag", false);
    seed.setString("activeEmpty", "");
    seed.setString("otherSetting", "kept");

    SessionController session;
    session.clearActiveWithContent();
    zowi::SessionStore result("ZowiDesktop", "ZowiApp");
    if (result.contains("activeZowiName") || result.contains("activeBattery")
        || result.contains("activeFlag") || !result.contains("activeEmpty")
        || result.getString("otherSetting") != "kept") {
        std::cerr << "Populated active keys were not cleared correctly\n";
        return 1;
    }

    session.clearActive();
    zowi::SessionStore forgotten("ZowiDesktop", "ZowiApp");
    if (forgotten.contains("activeEmpty") || forgotten.getString("otherSetting") != "kept") {
        std::cerr << "Forget cleanup did not remove the remaining active key\n";
        return 1;
    }
    return 0;
}
