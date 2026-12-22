#include "alerts.h"
#include "platform.h"
#include <QApplication>
#ifdef Q_OS_LINUX
#include <QDBusInterface>
#endif
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMenu>
#include <QMouseEvent>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPainter>
#include <QPainterPath>
#include <QSettings>
#include <QSignalBlocker>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QToolTip>

namespace {
const QColor colors[] = {QColor("#37485e"), QColor("#ffc260"),
                         QColor("#fc5864")};
struct Shape {
  QString name, state;
  QPainterPath path;
};

QList<Shape> shapes(QJsonArray rows) {
  QList<Shape> result;
  for (auto row : rows) {
    auto obj = row.toObject();
    Shape shape{key(obj["name"].toString()), key(obj["oblast"].toString()), {}};
    for (auto ring : obj["rings"].toArray()) {
      auto points = ring.toArray();
      QPolygonF polygon;
      for (int i = 0; i + 1 < points.size(); i += 2)
        polygon << QPointF(points[i].toDouble(), points[i + 1].toDouble());
      shape.path.addPolygon(polygon);
      shape.path.closeSubpath();
    }
    result << shape;
  }
  return result;
}
} // namespace

class Widget : public QWidget {
  QSettings settings;
  QNetworkAccessManager network;
  QSystemTrayIcon tray{QApplication::windowIcon()};
  QMenu menu;
  QList<Shape> regions, states;
  QHash<QString, QStringList> communities;
  Levels levels;
  QString selected = settings.value("region", "м. Київ").toString();
  int corner = settings.value("corner", 1).toInt();
  bool sound = settings.value("sound", false).toBool();
  bool notify = settings.value("notify", true).toBool();
  bool pending = false, preview = false;
  QDateTime updated;
  Level previous = Unknown;
  QTransform transform;
  QStringList unmatched;

  Level level(const Shape &s) const {
    Level value =
        std::max(levels.value(s.name, Quiet), levels.value(s.state, Quiet));
    for (const auto &community : communities.value(s.name))
      value = std::max(value, levels.value(community, Quiet));
    return value;
  }
  Level local() const {
    if (updated.isNull())
      return Unknown;
    for (const auto &s : regions)
      if (s.name == selected)
        return level(s);
    return Unknown;
  }
  QString status() const {
    switch (local()) {
    case Alarm:
      return "Тривога";
    case Threat:
      return "Загроза";
    case Quiet:
      return "Немає позначки";
    default:
      return pending ? "Оновлення…" : "Немає даних";
    }
  }
  void refresh() {
    if (pending || preview)
      return;
    pending = true;
    QNetworkRequest request(
        QUrl("https://map.ukrainealarm.com/api/v2/data/mapUpdate"));
    request.setRawHeader("Referer", "https://map.ukrainealarm.com/");
    request.setRawHeader("Cache-Control", "no-cache");
    request.setTransferTimeout(10000);
    auto reply = network.get(request);
    connect(reply, &QNetworkReply::readyRead, this, [reply] {
      if (reply->bytesAvailable() > 8000000)
        reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
      pending = false;
      reply->deleteLater();
      auto result = reply->error() == QNetworkReply::NoError
                        ? parseAlerts(reply->readAll())
                        : std::nullopt;
      if (!result) {
        updated = {};
        levels.clear();
        unmatched.clear();
      } else {
        apply(*result);
        auto current = local();
        if (current != previous && (current > Quiet || previous > Quiet)) {
          if (notify) {
            const QString message = selected + " · " + status();
#ifdef Q_OS_LINUX
            QDBusInterface service("org.freedesktop.Notifications",
                                   "/org/freedesktop/Notifications",
                                   "org.freedesktop.Notifications");
            if (service.isValid())
              service.asyncCall("Notify", QString("UA Alert"), uint(0),
                                QString("ua-alert"), QString("Тривога UA"),
                                message, QStringList{}, QVariantMap{}, -1);
            else
#endif
              tray.showMessage("Тривога UA", message);
          }
          if (sound && current > Quiet)
            QApplication::beep();
        }
        previous = current;
      }
      tray.setToolTip(selected + " · " + status());
      update();
    });
  }
  void apply(const Levels &data) {
    levels = data;
    updated = QDateTime::currentDateTime();
    unmatched = data.keys();
    for (const auto &s : regions) {
      unmatched.removeAll(s.name);
      unmatched.removeAll(s.state);
      for (const auto &name : communities.value(s.name))
        unmatched.removeAll(name);
    }
    unmatched.sort();
  }
  void selectRegion(QString name) {
    selected = name;
    settings.setValue("region", name);
    previous = local();
    tray.setToolTip(name + " · " + status());
    update();
  }
  void buildMenu() {
    menu.addAction("Оновити", this, [this] { refresh(); });
    auto locations = menu.addMenu("Мій район");
    QMap<QString, QMenu *> groups;
    QStringList names;
    for (const auto &s : regions)
      names << s.state;
    names.removeDuplicates();
    names.sort();
    for (auto state : names)
      groups[state] = locations->addMenu(state.isEmpty() ? "Міста" : state);
    for (const auto &s : regions)
      groups[s.state]->addAction(s.name, this,
                                 [this, name = s.name] { selectRegion(name); });
    auto position = menu.addMenu("Розташування");
    QStringList corners = {"Вгорі ліворуч", "Вгорі праворуч", "Внизу ліворуч",
                           "Внизу праворуч"};
    for (int i = 0; i < 4; i++)
      position->addAction(corners[i], this, [this, i] {
        settings.setValue("corner", corner = i);
        pinWidget(*this, i);
      });
    auto toggle = [this](QString title, QString id, bool &flag) {
      auto action = menu.addAction(title);
      action->setCheckable(true);
      action->setChecked(flag);
      connect(action, &QAction::toggled, this,
              [this, id, &flag](bool on) { settings.setValue(id, flag = on); });
    };
    toggle("Сповіщення", "notify", notify);
    toggle("Звуковий сигнал", "sound", sound);
    auto startup = menu.addAction("Запускати після входу");
    startup->setCheckable(true);
    startup->setChecked(autoStartEnabled());
    connect(startup, &QAction::toggled, this, [startup](bool enabled) {
      if (!setAutoStart(enabled)) {
        QSignalBlocker blocker(startup);
        startup->setChecked(autoStartEnabled());
        startup->setText("Не вдалося змінити автозапуск");
      }
    });
    auto missing = menu.addMenu("Поза картою");
    connect(&menu, &QMenu::aboutToShow, this, [this, missing] {
      missing->clear();
      for (auto name : unmatched)
        missing->addAction(name)->setEnabled(false);
      missing->menuAction()->setVisible(!unmatched.isEmpty());
    });
    menu.addSeparator();
    menu.addAction("Вийти", qApp, &QApplication::quit);
    tray.setContextMenu(&menu);
  }

public:
  explicit Widget(bool demo) : preview(demo) {
    setWindowTitle("Тривога UA");
    setWindowFlags(Qt::FramelessWindowHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setFixedSize(408, 362);
    QFile geo(":/Shared/Resources/geo.json"),
        places(":/Shared/Resources/hromady.json");
    if (!geo.open(QIODevice::ReadOnly) || !places.open(QIODevice::ReadOnly))
      qFatal("Missing map");
    auto map = QJsonDocument::fromJson(geo.readAll()).object();
    regions = shapes(map["raions"].toArray()) + shapes(map["cities"].toArray());
    states = shapes(map["oblasts"].toArray());
    if (regions.isEmpty() || states.isEmpty())
      qFatal("Invalid map");
    QHash<QString, QStringList> districts;
    for (auto item : QJsonDocument::fromJson(places.readAll()).array()) {
      auto place = item.toObject();
      districts[communityKey(place["name"].toString())]
          << key(place["raion"].toString());
    }
    // Never guess between identically named communities.
    for (auto it = districts.cbegin(); it != districts.cend(); ++it)
      if (it.value().size() == 1)
        communities[it.value().first()] << it.key();
    transform.translate(20, 60);
    double scale = 368 / map["width"].toDouble();
    transform.scale(scale, scale);
    if (preview) {
      selected = "м. Київ";
      apply({{"м. Київ", Alarm},
             {"Полтавська область", Threat},
             {"Сумський район", Alarm}});
      return;
    }
    buildMenu();
    prepareWidget(*this);
    pinWidget(*this, corner);
    show();
    QTimer::singleShot(0, this, [this] { pinWidget(*this, corner); });
    tray.show();
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
      if (updated.isValid() &&
          updated.secsTo(QDateTime::currentDateTime()) > 20) {
        updated = {};
        levels.clear();
        unmatched.clear();
        tray.setToolTip("Немає даних");
        update();
      }
      refresh();
    });
    timer->start(6000);
    refresh();
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QColor("#354153"));
    p.setBrush(QColor(17, 25, 38, 248));
    p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 20, 20);
    auto label = [&](QRect box, QString text, int size, QColor ink,
                     bool bold = false) {
      QFont f = font();
      f.setPixelSize(size);
      f.setBold(bold);
      p.setFont(f);
      p.setPen(ink);
      p.drawText(box, Qt::AlignVCenter,
                 p.fontMetrics().elidedText(text, Qt::ElideRight, box.width()));
    };
    QColor light("#edf4ff"), muted("#abbcd2");
    label({20, 10, 322, 24}, selected, 17, light, true);
    label({20, 34, 174, 20}, status(), 13,
          local() > Quiet ? colors[local()] : muted, true);
    label({202, 34, 158, 20}, preview ? "ДЕМО" : updated.toString("HH:mm:ss"),
          12, muted);
    label({358, 11, 40, 32}, "•••", 16, light);
    p.save();
    p.setTransform(transform);
    for (const auto &s : regions) {
      p.setPen(QPen(QColor("#152131"), 1));
      p.setBrush(updated.isValid() ? colors[level(s)] : QColor("#293444"));
      p.drawPath(s.path);
    }
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#9eaec1"), 1.35));
    for (const auto &s : states)
      p.drawPath(s.path);
    p.setPen(QPen(light, 3));
    for (const auto &s : regions)
      if (s.name == selected)
        p.drawPath(s.path);
    p.restore();
    for (int i = 0; i < 2; i++) {
      p.setPen(Qt::NoPen);
      p.setBrush(colors[2 - i]);
      p.drawEllipse(QPoint(25 + i * 105, 318), 5, 5);
      label({36 + i * 105, 308, 92, 20}, i ? "Загроза" : "Тривога", 12, light);
    }
    label({231, 308, 165, 20},
          unmatched.isEmpty()
              ? "UkraineAlarm"
              : QString("Поза картою: %1").arg(unmatched.size()),
          12, muted);
    label({20, 329, 370, 22}, "Не замінює офіційні сповіщення та сирени", 12,
          muted);
  }
  QString hit(QPointF point) const {
    auto xy = transform.inverted().map(point);
    for (auto it = regions.crbegin(); it != regions.crend(); ++it)
      if (it->path.contains(xy))
        return it->name;
    return {};
  }
  void mouseMoveEvent(QMouseEvent *event) override {
    auto name = hit(event->position());
    if (name.isEmpty())
      QToolTip::hideText();
    else
      QToolTip::showText(event->globalPosition().toPoint(), name, this);
  }
  void mousePressEvent(QMouseEvent *event) override {
    if (event->button() == Qt::RightButton || event->position().y() < 58)
      menu.popup(event->globalPosition().toPoint());
    else if (auto name = hit(event->position()); !name.isEmpty())
      selectRegion(name);
  }
};

int main(int argc, char **argv) {
  chooseBackend();
  QApplication app(argc, argv);
  app.setOrganizationName("UAAlert");
  app.setApplicationName("UAAlert");
  app.setWindowIcon(QIcon(":/docs/icon.png"));
  bool preview =
      app.arguments().size() == 3 && app.arguments().at(1) == "--preview";
  Widget widget(preview);
  if (preview)
    return widget.grab().save(app.arguments().at(2)) ? 0 : 1;
  return app.exec();
}
