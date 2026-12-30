#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QTimer>
#include <QVariantMap>
#include <vector>
#include "ota.h"

class Fleet : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList vehicles READ vehicles NOTIFY changed)
public:
    Fleet() {
        list_ = {{"Car A"}, {"Car B"}, {"Car C"}, {"Car D"}, {"Car E"}};
        list_[1].battery = 30;
        list_[2].moving = true;
        list_[3].installFails = true;
        list_[4].packageVerified = false;
        connect(&timer_, &QTimer::timeout, this, [this] {
            bool moved = false;
            for (auto& v : list_) {
                const State before = v.state;
                advance(v);
                moved = moved || v.state != before;
            }
            if (moved) emit changed();  // redraw only when something changed
        });
        timer_.start(1500);
        connect(this, &Fleet::changed, this, &Fleet::saveStatus);
        saveStatus();
    }
    QVariantList vehicles() const {
        static const char* names[] = {"Available", "Downloading", "Installing",
                                      "Done", "Rolled back", "Rejected"};
        QVariantList out;
        for (const auto& v : list_) {
            const bool open = v.state == State::Available;
            out << QVariantMap{
                {"name", QString::fromStdString(v.name)},
                {"info", QString("%1, battery %2 %, %3")
                     .arg(v.state == State::Done
                              ? QString("v%1 installed").arg(v.version)
                              : QString("v%1 to v%2").arg(v.version).arg(v.target))
                     .arg(v.battery).arg(v.moving ? "moving" : "parked")},
                {"state", open && !v.reason.empty() ? "Blocked"
                                                  : names[static_cast<int>(v.state)]},
                {"canFix", !v.reason.empty() && v.state != State::Done &&
                               v.state != State::Downloading && v.state != State::Installing},
                {"reason", QString::fromStdString(v.reason)},
                {"canApprove", open || v.state == State::RolledBack},
                {"canReject", open}};
        }
        return out;
    }
    Q_INVOKABLE void approveAt(int i) { if (valid(i)) { approve(list_[i]); emit changed(); } }
    Q_INVOKABLE void fixAt(int i) { if (valid(i)) { fix(list_[i]); emit changed(); } }
    Q_INVOKABLE void rejectAt(int i) { if (valid(i)) { reject(list_[i]); emit changed(); } }
signals:
    void changed();
private:
    // Read-only snapshot for the MCP server.
    void saveStatus() const {
        QSaveFile file(STATUS_FILE);
        if (!file.open(QIODevice::WriteOnly)) return;
        file.write(QJsonDocument(QJsonArray::fromVariantList(vehicles())).toJson());
        file.commit();
    }
    bool valid(int i) const { return i >= 0 && i < static_cast<int>(list_.size()); }
    std::vector<Vehicle> list_;
    QTimer timer_;
};

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    Fleet fleet;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("fleet", &fleet);
    engine.load(QUrl("qrc:/qml/Main.qml"));
    return engine.rootObjects().isEmpty() ? 1 : app.exec();
}

#include "main.moc"
