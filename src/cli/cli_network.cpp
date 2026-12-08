#include "cli_network.h"

#include <zowi/update_check.h>

#include <QEventLoop>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSysInfo>
#include <QUrl>

#include <cstdlib>
#include <fstream>
#include <sstream>

namespace zowi_cli {

UpdateSource detectUpdateSource()
{
#ifdef _WIN32
    return {"github", "windows"};
#elif defined(__APPLE__)
    return {};
#else
    // The same rule as the GUI's updatePlatform(): the apt suite from /etc/os-release,
    // or GitHub for an AppImage that is not on a supported distribution.
    std::ifstream file("/etc/os-release");
    std::ostringstream content;
    content << file.rdbuf();
    std::string suite = zowi::updateLinuxSuite(content.str(), QSysInfo::currentCpuArchitecture().toStdString());

    bool debianPackage = false;
#ifdef ZOWI_DEBIAN_PACKAGE
    debianPackage = true;
#endif
    const char *appImage = std::getenv("APPIMAGE");
    const std::string method = zowi::updateMethod(appImage && *appImage, debianPackage);
    if (suite.empty() && method == "appimage") suite = "github";
    return {suite, method};
#endif
}

HttpAnswer httpGet(const std::string &url, int timeoutMs)
{
    QNetworkAccessManager manager;
    QNetworkRequest request{QUrl(QString::fromStdString(url))};
    request.setRawHeader("User-Agent", "zowi_cli");
    request.setTransferTimeout(timeoutMs);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply *reply = manager.get(request);
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    HttpAnswer answer;
    answer.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    answer.answered = answer.status > 0;
    if (reply->error() == QNetworkReply::NoError && answer.status == 200) {
        answer.ok = true;
        answer.body = reply->readAll().toStdString();
    } else {
        answer.error = reply->errorString().toStdString();
    }
    reply->deleteLater();
    return answer;
}

} // namespace zowi_cli
