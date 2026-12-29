// Hook OS - Hook Admin (native Qt6 Widgets program)
// برنامج سطح المكتب لإدارة متجر Hook: دخول، إحصائيات، طلبات، تغيير حالة،
// تنبيه صوتي + بانر للطلبات الجديدة، كاش أوفلاين وطابور تعديلات، طباعة فاتورة وبوليصة شحن PDF.
// بيتكلم مع نفس API بتاع الموقع (Apps Script) بنفس صيغة الطلبات:
//   POST text/plain  { route, method, body, token }  ->  { s, d, token? }
// ملحوظة: البرنامج ده مستقل تمامًا (مش صفحة ويب ومش متصفح) ومش بيعدّل في كود الموقع.

#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QComboBox>
#include <QScrollArea>
#include <QFrame>
#include <QStackedWidget>
#include <QButtonGroup>
#include <QTimer>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QSettings>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextDocument>
#include <QPdfWriter>
#include <QPageSize>
#include <QPageLayout>
#include <QMarginsF>
#include <QFont>
#include <QIcon>
#include <QProcess>
#include <QDesktopServices>
#include <QClipboard>
#include <QGuiApplication>
#include <QMessageBox>
#include <QMenu>
#include <QLocale>
#include <QScrollBar>
#include <QStyle>
#include <QScreen>
#include <QShortcut>
#include <QSignalBlocker>
#include <QAction>
#include <QHash>
#include <QVector>
#include <QRegularExpression>
#include <algorithm>
#include <functional>

// ============================ ثوابت ومساعدات ============================

static const char *kSite = "https://hook-agency-eg.github.io/-";
static const char *kDefaultApi =
    "https://script.google.com/macros/s/AKfycbza7-AayzDekdajjXwbPD7V0NafWuBzyuoVsC5OZmapR2z5SoTePyGxxJv8R7fCuvXvpQ/exec";
static const char *kDing = "/opt/hook/admin/order-ding.wav";
static const char *kDemoFile = "/opt/hook/admin/demo.json";

static const QStringList &tabIds()
{
    static const QStringList ids = {"new", "post", "confirmed", "out", "done", "cancelled", "all"};
    return ids;
}

static QString statusName(const QString &s)
{
    if (s == "new") return QStringLiteral("جديد");
    if (s == "post") return QStringLiteral("مستني تحديد الشحن");
    if (s == "confirmed") return QStringLiteral("مؤكد");
    if (s == "out") return QStringLiteral("خرج للتوصيل");
    if (s == "done") return QStringLiteral("تم");
    if (s == "cancelled") return QStringLiteral("ملغي");
    if (s == "all") return QStringLiteral("كل الطلبات");
    return s;
}

static QString statusColor(const QString &s)
{
    if (s == "new") return "#fe502d";
    if (s == "post") return "#d9861a";
    if (s == "confirmed") return "#0a3f3b";
    if (s == "out") return "#2e6f9e";
    if (s == "done") return "#2e9e5b";
    return "#9b9184";
}

static bool truthy(const QJsonValue &v)
{
    if (v.isBool()) return v.toBool();
    if (v.isString()) return !v.toString().isEmpty();
    if (v.isDouble()) return v.toDouble() != 0.0;
    if (v.isObject()) return !v.toObject().isEmpty();
    if (v.isArray()) return !v.toArray().isEmpty();
    return false;
}

static QString esc(const QString &s)
{
    QString o = s;
    o.replace("&", "&amp;");
    o.replace("<", "&lt;");
    o.replace(">", "&gt;");
    o.replace("\"", "&quot;");
    return o;
}

static double num(const QJsonValue &v)
{
    if (v.isDouble()) return v.toDouble();
    if (v.isString()) {
        bool ok = false;
        double d = v.toString().toDouble(&ok);
        return ok ? d : 0.0;
    }
    return 0.0;
}

static QString jstr(const QJsonValue &v)
{
    if (v.isString()) return v.toString();
    if (v.isDouble()) {
        double d = v.toDouble();
        if (d == double(qint64(d))) return QString::number(qint64(d));
        return QString::number(d);
    }
    if (v.isBool()) return v.toBool() ? "1" : "0";
    return QString();
}

static QString fmtNum(double v)
{
    bool neg = v < 0;
    v = qAbs(v);
    QLocale en(QLocale::English, QLocale::UnitedStates);
    if (qAbs(v - double(qRound(v))) < 0.005)
        return (neg ? "-" : "") + en.toString((qlonglong)qRound(v));
    QString s = en.toString(v, 'f', 2);
    while (s.endsWith('0')) s.chop(1);
    if (s.endsWith('.')) s.chop(1);
    return (neg ? "-" : "") + s;
}

static QString money(double v) { return fmtNum(v) + QStringLiteral(" ج.م"); }

static qint64 parseAt(const QString &s)
{
    if (s.isEmpty()) return 0;
    QDateTime d = QDateTime::fromString(s, Qt::ISODateWithMs);
    if (!d.isValid()) d = QDateTime::fromString(s, Qt::ISODate);
    if (!d.isValid()) {
        // احتياطي: نشيل أي حاجة بعد التاريخ والوقت (زي +02:00 أو أجزاء من الثانية)
        static const QRegularExpression re("^(\\d{4}-\\d{2}-\\d{2})[T ](\\d{2}:\\d{2}(?::\\d{2})?)");
        QRegularExpressionMatch m = re.match(s.trimmed());
        if (m.hasMatch()) d = QDateTime::fromString(m.captured(1) + "T" + m.captured(2), Qt::ISODate);
    }
    return d.isValid() ? d.toMSecsSinceEpoch() : 0;
}

static QString whenText(const QString &s)
{
    qint64 ms = parseAt(s);
    if (!ms) return s;
    QDateTime d = QDateTime::fromMSecsSinceEpoch(ms);
    int h = d.time().hour();
    int h12 = h % 12;
    if (h12 == 0) h12 = 12;
    QString t = QString("%1:%2").arg(h12, 2, 10, QChar('0')).arg(d.time().minute(), 2, 10, QChar('0'));
    return d.toString("yyyy/MM/dd") + QStringLiteral(" · ") + t + (h < 12 ? QStringLiteral(" ص") : QStringLiteral(" م"));
}

static QString timeOnly(qint64 ms)
{
    QDateTime d = QDateTime::fromMSecsSinceEpoch(ms);
    return d.toString("HH:mm:ss");
}

static QString invOf(const QJsonObject &o)
{
    QString inv = jstr(o.value("extra").toObject().value("inv"));
    return inv.isEmpty() ? jstr(o.value("id")) : inv;
}

static QJsonObject shipOf(const QJsonObject &o)
{
    return o.value("extra").toObject().value("ship").toObject();
}

static QJsonArray itemsOf(const QJsonObject &o)
{
    return o.value("items").toArray();
}

static double qtyOf(const QJsonObject &i)
{
    if (i.contains("q")) return num(i.value("q"));
    if (i.contains("qty")) return num(i.value("qty"));
    return 1.0;
}

static double dueOf(const QJsonObject &o)
{
    return qMax(0.0, num(o.value("total")) - num(o.value("extra").toObject().value("paid")));
}

static QString payName(const QJsonObject &extra)
{
    QString p = jstr(extra.value("pay"));
    if (p == "cod") return QStringLiteral("الدفع عند الاستلام");
    if (p == "wallet") return QStringLiteral("محفظة الموبايل");
    if (p == "instapay") return QStringLiteral("InstaPay");
    if (p == "transfer") return QStringLiteral("تحويل");
    return p.isEmpty() ? QStringLiteral("غير محدد") : p;
}

static QString itemName(const QJsonObject &i)
{
    QString n = jstr(i.value("name"));
    if (!n.isEmpty()) return n;
    n = jstr(i.value("sku"));
    if (!n.isEmpty()) return n;
    return truthy(i.value("custom")) ? QStringLiteral("طلب خاص / كاستم") : QStringLiteral("منتج");
}

static bool itemPrice(const QJsonObject &i, double &out)
{
    if (i.contains("price")) { out = num(i.value("price")); return true; }
    if (i.contains("p")) { out = num(i.value("p")); return true; }
    if (i.contains("unit")) { out = num(i.value("unit")); return true; }
    return false;
}

static QString locOf(const QJsonObject &sh)
{
    if (jstr(sh.value("region")) == "post") {
        QString base = (jstr(sh.value("post")) == "branch") ? QStringLiteral("استلام من مكتب البريد") : QStringLiteral("توصيل للباب");
        QString area = jstr(sh.value("area"));
        return area.isEmpty() ? base : base + " - " + area;
    }
    QString a = jstr(sh.value("custom"));
    if (a.isEmpty()) a = jstr(sh.value("regionName"));
    QString b = jstr(sh.value("area"));
    if (!a.isEmpty() && !b.isEmpty()) return a + " - " + b;
    return a.isEmpty() ? b : a;
}

// ============================ طبقة الاتصال بالـ API ============================

class Api : public QObject
{
public:
    explicit Api(QObject *parent = nullptr) : QObject(parent), mgr(new QNetworkAccessManager(this))
    {
        baseUrl = qEnvironmentVariable("HOOK_ADMIN_API", QString::fromLatin1(kDefaultApi));
    }

    QNetworkAccessManager *mgr;
    QString baseUrl;
    QString token;
    bool remember = false;

    QString getToken() const
    {
        if (!token.isEmpty()) return token;
        if (remember) return QSettings("Hook", "HookAdmin").value("token").toString();
        return QString();
    }

    void setToken(const QString &t, bool keep)
    {
        token = t;
        remember = keep;
        QSettings s("Hook", "HookAdmin");
        if (keep) s.setValue("token", t);
        else s.remove("token");
    }

    void clearToken()
    {
        token.clear();
        QSettings s("Hook", "HookAdmin");
        s.remove("token");
    }

    // cb(status, d, raw, networkError)
    void call(const QString &route, const QString &method, const QJsonValue &body, bool noToken,
              std::function<void(int, QJsonObject, QJsonObject, bool)> cb)
    {
        QJsonObject payload;
        payload["route"] = route;
        payload["method"] = method.toUpper();
        payload["body"] = (body.isUndefined() || body.isNull()) ? QJsonValue(QJsonValue::Null) : body;
        payload["token"] = noToken ? QString() : getToken();

        QNetworkRequest req{QUrl(baseUrl)};
        req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("text/plain;charset=utf-8"));
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        req.setTransferTimeout(25000);

        QNetworkReply *r = mgr->post(req, QJsonDocument(payload).toJson(QJsonDocument::Compact));
        connect(r, &QNetworkReply::finished, this, [this, r, cb, noToken]() {
            QByteArray bytes = r->readAll();
            r->deleteLater();
            QJsonParseError pe;
            QJsonDocument doc = QJsonDocument::fromJson(bytes, &pe);
            if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
                cb(-1, QJsonObject(), QJsonObject(), true);
                return;
            }
            QJsonObject j = doc.object();
            if (j.value("token").isString() && !j.value("token").toString().isEmpty()) {
                bool stored = !QSettings("Hook", "HookAdmin").value("token").toString().isEmpty();
                setToken(j.value("token").toString(), remember || stored);
            }
            QJsonObject d = j.value("d").toObject();
            int st = j.contains("s") ? j.value("s").toInt(200) : 200;
            Q_UNUSED(noToken);
            cb(st, d, j, false);
        });
    }
};

// ============================ كارت الطلب ============================

class OrderCard : public QFrame
{
public:
    OrderCard(const QJsonObject &o, QWidget *parent = nullptr) : QFrame(parent), order(o)
    {
        id = jstr(o.value("id"));
        status = jstr(o.value("status"));
        if (status.isEmpty()) status = "new";

        setObjectName("card");
        setProperty("newOrder", status == "new");
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        auto *root = new QVBoxLayout(this);
        root->setContentsMargins(16, 14, 16, 14);
        root->setSpacing(10);

        // ---- الهيدر ----
        auto *head = new QHBoxLayout;
        head->setSpacing(10);
        auto *inv = new QLabel("#" + invOf(o));
        inv->setObjectName("inv");
        head->addWidget(inv);
        auto *badge = new QLabel(statusName(status));
        badge->setStyleSheet(QString("background-color:%1; color:#fffdef; border-radius:9px; padding:3px 11px; font-size:9pt; font-weight:bold;").arg(statusColor(status)));
        head->addWidget(badge);
        auto *when = new QLabel(whenText(jstr(o.value("at"))));
        when->setObjectName("dim");
        head->addWidget(when);
        head->addStretch(1);
        auto *total = new QLabel(money(num(o.value("total"))));
        total->setObjectName("total");
        head->addWidget(total);
        root->addLayout(head);

        // ---- الجسم: 3 صناديق ----
        QJsonObject ex = o.value("extra").toObject();
        QJsonObject sh = shipOf(o);
        QJsonArray its = itemsOf(o);
        double paid = num(ex.value("paid"));
        double due = dueOf(o);

        auto *body = new QHBoxLayout;
        body->setSpacing(10);

        // العميل والشحن
        auto *boxC = new QFrame;
        boxC->setObjectName("box");
        auto *layC = new QVBoxLayout(boxC);
        layC->setContentsMargins(12, 10, 12, 10);
        layC->setSpacing(4);
        auto *tC = new QLabel(QStringLiteral("العميل والشحن"));
        tC->setObjectName("boxTitle");
        layC->addWidget(tC);
        QString cname = jstr(sh.value("name"));
        if (cname.isEmpty()) cname = jstr(o.value("user"));
        if (cname.isEmpty()) cname = QStringLiteral("عميل");
        auto *lbName = new QLabel(cname);
        lbName->setObjectName("who");
        lbName->setTextFormat(Qt::PlainText);
        lbName->setWordWrap(true);
        layC->addWidget(lbName);
        QString phone = jstr(sh.value("phone"));
        if (!phone.isEmpty()) {
            auto *lbPhone = new QLabel(phone);
            lbPhone->setObjectName("phone");
            lbPhone->setTextFormat(Qt::PlainText);
            lbPhone->setTextInteractionFlags(Qt::TextSelectableByMouse);
            layC->addWidget(lbPhone);
        }
        QString loc = locOf(sh);
        if (!loc.isEmpty()) {
            auto *l = new QLabel(QStringLiteral("المنطقة: ") + loc);
            l->setObjectName("dim");
            l->setTextFormat(Qt::PlainText);
            l->setWordWrap(true);
            layC->addWidget(l);
        }
        QString addr = jstr(sh.value("address"));
        if (!addr.isEmpty()) {
            auto *l = new QLabel(QStringLiteral("العنوان: ") + addr);
            l->setObjectName("dim");
            l->setTextFormat(Qt::PlainText);
            l->setWordWrap(true);
            layC->addWidget(l);
        }
        layC->addStretch(1);
        body->addWidget(boxC, 11);

        // الطلبات
        auto *boxI = new QFrame;
        boxI->setObjectName("box");
        auto *layI = new QVBoxLayout(boxI);
        layI->setContentsMargins(12, 10, 12, 10);
        layI->setSpacing(5);
        int pieces = 0;
        for (const QJsonValue &v : its) pieces += int(qtyOf(v.toObject()));
        auto *tI = new QLabel(QString("الطلبات (%1 صنف · %2 قطعة)").arg(its.size()).arg(pieces));
        tI->setObjectName("boxTitle");
        layI->addWidget(tI);
        if (its.isEmpty()) {
            auto *l = new QLabel(QStringLiteral("مفيش أصناف مفصّلة"));
            l->setObjectName("dim");
            layI->addWidget(l);
        } else {
            for (const QJsonValue &v : its) {
                QJsonObject it = v.toObject();
                auto *row = new QHBoxLayout;
                row->setSpacing(8);
                auto *nm = new QLabel(itemName(it));
                nm->setWordWrap(true);
                nm->setTextFormat(Qt::PlainText);
                row->addWidget(nm, 1);
                auto *q = new QLabel("× " + fmtNum(qtyOf(it)));
                q->setObjectName("dim");
                row->addWidget(q);
                layI->addLayout(row);
            }
        }
        layI->addStretch(1);
        body->addWidget(boxI, 11);

        // الحساب
        auto *boxM = new QFrame;
        boxM->setObjectName("box");
        auto *layM = new QVBoxLayout(boxM);
        layM->setContentsMargins(12, 10, 12, 10);
        layM->setSpacing(5);
        auto *tM = new QLabel(QStringLiteral("الحساب"));
        tM->setObjectName("boxTitle");
        layM->addWidget(tM);
        auto addMoney = [layM](const QString &label, const QString &value, const QString &valueObj) {
            auto *row = new QHBoxLayout;
            auto *l = new QLabel(label);
            row->addWidget(l, 1);
            auto *v = new QLabel(value);
            if (!valueObj.isEmpty()) v->setObjectName(valueObj);
            else v->setStyleSheet("font-weight:bold;");
            row->addWidget(v);
            layM->addLayout(row);
        };
        addMoney(QStringLiteral("الإجمالي"), money(num(o.value("total"))), "moneyBold");
        addMoney(QStringLiteral("مدفوع"), money(paid), "");
        addMoney(QStringLiteral("متبقي"), money(due), "moneyDue");
        auto *pay = new QLabel(QStringLiteral("الدفع: ") + payName(ex));
        pay->setObjectName("dim");
        pay->setTextFormat(Qt::PlainText);
        pay->setWordWrap(true);
        layM->addWidget(pay);
        layM->addStretch(1);
        body->addWidget(boxM, 8);

        root->addLayout(body);

        // ---- تفاصيل أكثر ----
        QStringList more;
        if (!jstr(sh.value("notes")).isEmpty()) more << QStringLiteral("ملاحظات العميل: ") + jstr(sh.value("notes"));
        if (!jstr(sh.value("floor")).isEmpty()) more << QStringLiteral("الدور: ") + jstr(sh.value("floor"));
        if (!jstr(sh.value("apt")).isEmpty()) more << QStringLiteral("الشقة: ") + jstr(sh.value("apt"));
        if (truthy(ex.value("pickup"))) more << QStringLiteral("استلام من الفرع");
        if (!jstr(sh.value("post")).isEmpty())
            more << QStringLiteral("البريد: ") + (jstr(sh.value("post")) == "branch" ? QStringLiteral("استلام من المكتب") : QStringLiteral("توصيل للباب"));
        if (!jstr(o.value("user")).isEmpty()) more << QStringLiteral("الحساب: ") + jstr(o.value("user"));
        if (ex.contains("subtotal")) more << QStringLiteral("إجمالي المنتجات: ") + money(num(ex.value("subtotal")));
        if (num(ex.value("discount")) > 0) more << QStringLiteral("الخصم: ") + money(num(ex.value("discount")));
        if (num(sh.value("fee")) > 0) more << QStringLiteral("الشحن: ") + money(num(sh.value("fee")));
        if (!jstr(ex.value("receiptId")).isEmpty()) more << QStringLiteral("فيه صورة إيصال دفع مرفوعة على الموقع");
        if (!jstr(ex.value("req")).isEmpty()) more << QStringLiteral("طلب خاص رقم: ") + jstr(ex.value("req"));
        more << QStringLiteral("رقم الطلب الداخلي: ") + id;

        auto *moreLbl = new QLabel(more.join("\n"));
        moreLbl->setObjectName("dim");
        moreLbl->setTextFormat(Qt::PlainText);
        moreLbl->setWordWrap(true);
        moreLbl->setTextInteractionFlags(Qt::TextSelectableByMouse);
        moreLbl->setVisible(false);
        root->addWidget(moreLbl);

        // ---- الأزرار ----
        auto *acts = new QHBoxLayout;
        acts->setSpacing(8);
        combo = new QComboBox;
        combo->setMinimumWidth(170);
        for (const QString &k : tabIds()) {
            if (k == "all") continue;
            combo->addItem(statusName(k), k);
        }
        int curIdx = combo->findData(status);
        if (curIdx >= 0) combo->setCurrentIndex(curIdx);
        combo->setToolTip(QStringLiteral("تغيير حالة الطلب"));
        acts->addWidget(combo);
        connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
            if (idx < 0) return;
            QString v = combo->itemData(idx).toString();
            if (v == status) return;
            if (v == "cancelled") {
                auto btn = QMessageBox::question(this, QStringLiteral("إلغاء الطلب"),
                                                 QStringLiteral("متأكد إنك عايز تلغي الطلب #") + invOf(order) + "؟");
                if (btn != QMessageBox::Yes) {
                    QSignalBlocker b(combo);
                    int old = combo->findData(status);
                    if (old >= 0) combo->setCurrentIndex(old);
                    return;
                }
            }
            if (onStatus) onStatus(id, v);
        });

        auto addBtn = [this, acts](const QString &text, const QString &obj) {
            auto *b = new QPushButton(text);
            b->setObjectName(obj);
            b->setCursor(Qt::PointingHandCursor);
            acts->addWidget(b);
            return b;
        };

        if (status == "new" || status == "post") {
            QPushButton *b = addBtn(QStringLiteral("✓ تأكيد الطلب"), "primarySmall");
            connect(b, &QPushButton::clicked, this, [this]() { if (onStatus) onStatus(id, QStringLiteral("confirmed")); });
        }
        {
            QPushButton *b = addBtn(QStringLiteral("فاتورة"), "ghostSmall");
            connect(b, &QPushButton::clicked, this, [this]() { if (onInvoice) onInvoice(id); });
        }
        {
            QPushButton *b = addBtn(QStringLiteral("بوليصة شحن"), "ghostSmall");
            connect(b, &QPushButton::clicked, this, [this]() { if (onLabel) onLabel(id); });
        }
        {
            QPushButton *b = addBtn(QStringLiteral("تفاصيل أكثر"), "ghostSmall");
            connect(b, &QPushButton::clicked, moreLbl, [moreLbl]() { moreLbl->setVisible(!moreLbl->isVisible()); });
        }
        if (!phone.isEmpty()) {
            QPushButton *b = addBtn(QStringLiteral("نسخ الموبايل"), "ghostSmall");
            connect(b, &QPushButton::clicked, this, [this, phone]() {
                if (QClipboard *cb = QGuiApplication::clipboard()) cb->setText(phone);
                if (onNotify) onNotify(QStringLiteral("اتنسخ: ") + phone);
            });
        }
        acts->addStretch(1);
        root->addLayout(acts);

        style()->unpolish(this);
        style()->polish(this);
    }

    QString orderId() const { return id; }

    void flash()
    {
        setProperty("flash", true);
        style()->unpolish(this);
        style()->polish(this);
        QTimer::singleShot(2600, this, [this]() {
            setProperty("flash", false);
            style()->unpolish(this);
            style()->polish(this);
        });
    }

    std::function<void(const QString &, const QString &)> onStatus;
    std::function<void(const QString &)> onInvoice;
    std::function<void(const QString &)> onLabel;
    std::function<void(const QString &)> onNotify;

private:
    QJsonObject order;
    QString id;
    QString status;
    QComboBox *combo = nullptr;
};

// ============================ النافذة الرئيسية ============================

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget *parent = nullptr) : QMainWindow(parent)
    {
        setWindowTitle(QStringLiteral("Hook Admin — إدارة المتجر"));
        setWindowIcon(QIcon("/usr/share/icons/hicolor/256x256/apps/hook-os.png"));
        // مقاس مبدئي على قد الشاشة المتاحة (عشان النافذة ما تطلعش بره الشاشة على 1280×800)
        QRect ag(0, 0, 1280, 800);
        if (QScreen *scr = QGuiApplication::primaryScreen()) ag = scr->availableGeometry();
        int winW = qBound(qMin(960, ag.width()), ag.width() - 40, 1320);
        int winH = qBound(qMin(640, ag.height()), ag.height() - 40, 860);
        resize(winW, winH);
        setMinimumSize(qMin(1024, winW), qMin(680, winH));
        move(ag.center() - QPoint(winW / 2, winH / 2));

        QSettings st("Hook", "HookAdmin");
        remember = true;
        api.remember = true;
        storedRemember = st.contains("token");
        if (!storedRemember) {
            // التوكن مش محفوظ: نقرأه لو موجود بس مش هنكتبه
            api.remember = false;
            api.token = st.value("token").toString();
            st.remove("token");
        }

        buildStyle();
        buildUi();

        // مؤقتات المزامنة والطوارئ
        pollTimer = new QTimer(this);
        pollTimer->setInterval(8000);
        connect(pollTimer, &QTimer::timeout, this, [this]() {
            if (demoMode || api.getToken().isEmpty()) return;
            if (appPage->isVisible()) refresh(true);
        });
        pollTimer->start();

        queueTimer = new QTimer(this);
        queueTimer->setInterval(12000);
        connect(queueTimer, &QTimer::timeout, this, [this]() {
            if (!demoMode && online && appPage->isVisible()) flushQueue();
        });
        queueTimer->start();

        titleTimer = new QTimer(this);
        titleTimer->setInterval(700);
        connect(titleTimer, &QTimer::timeout, this, [this]() {
            flashOn = !flashOn;
            if (flashOn) setWindowTitle(QString("🔔 %1 طلب جديد!").arg(flashN));
            else setWindowTitle(QStringLiteral("Hook Admin — إدارة المتجر"));
            if (++flashTicks > 16) {
                titleTimer->stop();
                setWindowTitle(QStringLiteral("Hook Admin — إدارة المتجر"));
            }
        });

        // وضع تجريبي (بيانات محفوظة محليًا) — للاختبار وبدون إنترنت
        if (qEnvironmentVariableIsSet("HOOK_ADMIN_DEMO")) {
            QFile f(qEnvironmentVariable("HOOK_ADMIN_DEMO_FILE", QString::fromLatin1(kDemoFile)));
            if (f.open(QIODevice::ReadOnly)) {
                QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
                demoMode = true;
                orders = doc.isArray() ? doc.array() : doc.object().value("orders").toArray();
                online = false;
                lastSync = QDateTime::currentMSecsSinceEpoch();
                booted = true;
                showApp();
                paintAll();
                QString pd = qEnvironmentVariable("HOOK_ADMIN_DEMO_PRINT");
                if (!pd.isEmpty() && !orders.isEmpty()) {
                    QTimer::singleShot(1200, this, [this, pd]() {
                        printDoc(false, orders.at(0).toObject(), pd, false);
                        printDoc(true, orders.at(0).toObject(), pd, false);
                    });
                }
                return;
            }
        }

        // استرجاع آخر جلسة / آخر بيانات
        QString hint = st.value("token.hint").toString();
        if (!hint.isEmpty()) loginId->setText(hint);
        if (!api.getToken().isEmpty()) {
            setLoginBusy(true);
            initAfterLogin(true);
        } else {
            showLogin(QString());
        }
    }

private:
    // ---------- الحالة ----------
    Api api;
    bool online = false;
    bool syncing = false;
    bool booted = false;
    bool queueBusy = false;
    bool demoMode = false;
    bool remember = true;
    bool storedRemember = false;
    qint64 lastSync = 0;
    bool hasAlert = false;
    QJsonObject alertOrder;
    QString filter = "new";
    QJsonArray orders;
    QString pendingScrollId;
    QJsonObject user;
    bool flashOn = false;
    int flashN = 0;
    int flashTicks = 0;

    // ---------- الواجهة ----------
    QStackedWidget *stack = nullptr;
    QWidget *loginPage = nullptr;
    QWidget *appPage = nullptr;
    QLineEdit *loginId = nullptr;
    QLineEdit *loginPw = nullptr;
    QCheckBox *loginRemember = nullptr;
    QLabel *loginErr = nullptr;
    QPushButton *loginBtn = nullptr;

    QLabel *netPill = nullptr;
    QLabel *queuePill = nullptr;
    QLabel *lastSyncLbl = nullptr;
    QFrame *banner = nullptr;
    QLabel *bannerTxt = nullptr;
    QLabel *toastLbl = nullptr;
    QLineEdit *search = nullptr;
    QLabel *countLbl = nullptr;
    QScrollArea *scroll = nullptr;
    QWidget *listHost = nullptr;
    QVBoxLayout *listLay = nullptr;
    QButtonGroup *tabGroup = nullptr;
    QHash<QString, QPushButton *> tabBtns;
    QLabel *pageTitle = nullptr;

    struct Kpi { QLabel *label; QLabel *value; };
    QVector<Kpi> kpis;
    QTimer *toastTimer = nullptr;
    QTimer *pollTimer = nullptr;
    QTimer *queueTimer = nullptr;
    QTimer *titleTimer = nullptr;

    // ---------- مسارات التخزين ----------
    QString dataDir() const
    {
        QString d = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (d.isEmpty()) d = QDir::homePath() + "/.local/share/Hook/HookAdmin";
        QDir().mkpath(d);
        return d;
    }

    QJsonDocument readJson(const QString &name) const
    {
        QFile f(dataDir() + "/" + name);
        if (!f.open(QIODevice::ReadOnly)) return QJsonDocument();
        return QJsonDocument::fromJson(f.readAll());
    }

    void writeJson(const QString &name, const QJsonDocument &doc) const
    {
        QFile f(dataDir() + "/" + name);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) f.write(doc.toJson(QJsonDocument::Compact));
    }

    QJsonObject loadCache() const
    {
        QJsonDocument d = readJson("cache.json");
        return d.isObject() ? d.object() : QJsonObject();
    }

    void saveCache() const
    {
        QJsonObject c;
        c["at"] = double(lastSync);
        QJsonArray a;
        for (int i = 0; i < orders.size() && i < 80; ++i) a.append(orders.at(i));
        c["orders"] = a;
        writeJson("cache.json", QJsonDocument(c));
    }

    QStringList loadSeen() const
    {
        QJsonDocument d = readJson("seen.json");
        QStringList out;
        for (const QJsonValue &v : d.array()) out << jstr(v);
        return out;
    }

    void saveSeen(const QStringList &ids) const
    {
        QJsonArray a;
        for (const QString &s : ids.mid(qMax(0, ids.size() - 400))) a.append(s);
        writeJson("seen.json", QJsonDocument(a));
    }

    QJsonArray loadQueue() const
    {
        QJsonDocument d = readJson("queue.json");
        return d.isArray() ? d.array() : QJsonArray();
    }

    void saveQueue(const QJsonArray &a) const
    {
        QJsonArray trimmed;
        for (int i = qMax(0, a.size() - 50); i < a.size(); ++i) trimmed.append(a.at(i));
        writeJson("queue.json", QJsonDocument(trimmed));
    }

    // ---------- واجهة ----------
    void buildStyle()
    {
        setStyleSheet(R"QSS(
QMainWindow { background: #fffdef; }
QWidget#page, QWidget#loginPage, QWidget#appPage { background: #fffdef; }
QFrame#topbar { background: #0a3f3b; }
QFrame#topbar QLabel { color: #fffdef; background: transparent; }
QLabel#brandTitle { font-size: 15pt; font-weight: 900; }
QLabel#brandSub { color: #b9d6cf; font-size: 8.5pt; }
QLabel#netPill { background: #124b46; border-radius: 11px; padding: 4px 12px; color: #fffdef; font-size: 9pt; }
QLabel#queuePill { background: #fe502d; border-radius: 11px; padding: 4px 12px; color: #fffdef; font-size: 9pt; font-weight: bold; }
QFrame#topbar QPushButton { background: #124b46; color: #fffdef; border: 1px solid #1c5a54; border-radius: 9px; padding: 6px 12px; font-size: 9.5pt; }
QFrame#topbar QPushButton:hover { background: #17524c; }
QFrame#topbar QPushButton#logoutBtn { background: transparent; }
QLabel#pageTitle { font-size: 16pt; font-weight: 900; color: #1d1d1b; }
QLabel#pageSub { color: #6b6455; font-size: 9.5pt; }
QFrame#banner { background: #fe502d; border-radius: 0px; }
QFrame#banner QLabel { color: #fffdef; font-weight: bold; font-size: 11pt; background: transparent; }
QFrame#banner QPushButton { background: #fffdef; color: #fe502d; border: 0; border-radius: 9px; padding: 6px 14px; font-weight: bold; }
QFrame#banner QPushButton#bannerClose { background: rgba(0,0,0,60); color: #fffdef; }
QFrame#kpi { background: #fffef7; border: 1px solid #e7dcc6; border-radius: 14px; }
QFrame#kpi QLabel { background: transparent; }
QLabel#kpiLabel { color: #6b6455; font-size: 9pt; }
QLabel#kpiValue { color: #1d1d1b; font-size: 15pt; font-weight: 900; }
QPushButton#tab { background: transparent; border: 1px solid #e7dcc6; border-radius: 15px; padding: 6px 13px; color: #6b6455; font-weight: bold; font-size: 9.5pt; }
QPushButton#tab:checked { background: #fe502d; color: #fffdef; border-color: #fe502d; }
QLineEdit { background: #fffef7; border: 1px solid #e7dcc6; border-radius: 10px; padding: 8px 12px; color: #1d1d1b; font-size: 10.5pt; selection-background-color: #fe502d; selection-color: #fffdef; }
QLineEdit:focus { border: 2px solid #fe502d; }
QPushButton#primary { background: #fe502d; color: #fffdef; border: 0; border-radius: 11px; padding: 10px 20px; font-weight: bold; font-size: 11pt; }
QPushButton#primary:hover { background: #e84524; }
QPushButton#primary:disabled { background: #f3b3a4; }
QPushButton#ghost { background: #fffef7; color: #1d1d1b; border: 1px solid #e7dcc6; border-radius: 10px; padding: 7px 12px; }
QPushButton#ghost:hover { background: #fff3e6; }
QPushButton#primarySmall { background: #fe502d; color: #fffdef; border: 0; border-radius: 9px; padding: 6px 13px; font-weight: bold; font-size: 9.5pt; }
QPushButton#primarySmall:hover { background: #e84524; }
QPushButton#ghostSmall { background: #fffef7; color: #1d1d1b; border: 1px solid #e7dcc6; border-radius: 9px; padding: 6px 11px; font-size: 9.5pt; }
QPushButton#ghostSmall:hover { background: #fff3e6; }
QPushButton#link { background: transparent; border: 0; color: #fe502d; font-weight: bold; padding: 4px 6px; }
QPushButton#link:hover { color: #c8391b; }
QFrame#loginCard { background: #fffef7; border: 1px solid #e7dcc6; border-radius: 24px; }
QLabel#loginTitle { font-size: 20pt; font-weight: 900; color: #1d1d1b; }
QLabel#loginSub { color: #6b6455; font-size: 10pt; }
QLabel#fieldLabel { color: #6b6455; font-size: 9.5pt; font-weight: bold; }
QLabel#loginErr { color: #d8381a; font-size: 9.5pt; font-weight: bold; }
QLabel#logoBig { background: #fe502d; color: #fffdef; border-radius: 14px; font-size: 22pt; font-weight: 900; }
QLabel#logoSmall { background: #fe502d; color: #fffdef; border-radius: 10px; font-size: 15pt; font-weight: 900; }
QFrame#card { background: #fffef7; border: 1px solid #e7dcc6; border-radius: 16px; }
QFrame#card[newOrder="true"] { border: 2px solid #fe502d; }
QFrame#card[flash="true"] { border: 2px solid #fe502d; background-color: #fff5ea; }
QFrame#box { background: #fdf8ec; border: 1px solid #efe5d2; border-radius: 11px; }
QFrame#box QLabel { background: transparent; }
QLabel#boxTitle { color: #6b6455; font-size: 8.5pt; font-weight: bold; }
QLabel#who { font-size: 11.5pt; font-weight: bold; color: #1d1d1b; }
QLabel#phone { font-size: 11pt; font-weight: bold; color: #fe502d; }
QLabel#inv { color: #fe502d; font-size: 14pt; font-weight: 900; }
QLabel#total { color: #1d1d1b; font-size: 13pt; font-weight: 900; }
QLabel#dim { color: #6b6455; font-size: 9.5pt; }
QLabel#moneyBold { font-weight: bold; color: #1d1d1b; }
QLabel#moneyDue { font-weight: bold; color: #fe502d; }
QComboBox { background: #fffef7; border: 1px solid #e7dcc6; border-radius: 9px; padding: 5px 10px; color: #1d1d1b; }
QComboBox QAbstractItemView { background: #fffef7; color: #1d1d1b; selection-background-color: #fe502d; selection-color: #fffdef; }
QLabel#toast { border-radius: 10px; padding: 8px 14px; font-weight: bold; }
QLabel#queueInfo { color: #6b6455; font-size: 9pt; }
QLabel#emptyBox { background: #fffef7; border: 1px dashed #d9cdb8; border-radius: 18px; padding: 28px; color: #6b6455; font-size: 11pt; }
QScrollArea { border: 0; background: transparent; }
QWidget#listHost { background: transparent; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar::handle:vertical { background: #e0d3bc; border-radius: 5px; min-height: 30px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QMenu { background: #fffef7; border: 1px solid #e7dcc6; padding: 6px; }
QMenu::item { padding: 7px 22px; color: #1d1d1b; border-radius: 6px; }
QMenu::item:selected { background: #fe502d; color: #fffdef; }
QCheckBox { color: #1d1d1b; }
)QSS");
    }

    QPushButton *makeLinkBtn(const QString &text, const QString &url)
    {
        auto *b = new QPushButton(text);
        b->setObjectName("link");
        b->setCursor(Qt::PointingHandCursor);
        b->setFlat(true);
        connect(b, &QPushButton::clicked, this, [url]() {
            QDesktopServices::openUrl(QUrl(QString::fromLatin1(kSite) + url));
        });
        return b;
    }

    void buildUi()
    {
        stack = new QStackedWidget;
        stack->setObjectName("stack");
        setCentralWidget(stack);

        // ================= صفحة الدخول =================
        loginPage = new QWidget;
        loginPage->setObjectName("loginPage");
        auto *lp = new QVBoxLayout(loginPage);
        lp->setContentsMargins(24, 24, 24, 24);
        lp->addStretch(1);

        auto *card = new QFrame;
        card->setObjectName("loginCard");
        card->setFixedWidth(460);
        auto *cl = new QVBoxLayout(card);
        cl->setContentsMargins(34, 30, 34, 26);
        cl->setSpacing(10);

        auto *brandRow = new QHBoxLayout;
        brandRow->setSpacing(12);
        auto *logo = new QLabel("H");
        logo->setObjectName("logoBig");
        logo->setAlignment(Qt::AlignCenter);
        logo->setFixedSize(58, 58);
        brandRow->addWidget(logo);
        auto *brandCol = new QVBoxLayout;
        brandCol->setSpacing(0);
        auto *lt = new QLabel(QStringLiteral("Hook Admin"));
        lt->setObjectName("loginTitle");
        brandCol->addWidget(lt);
        auto *ls = new QLabel(QStringLiteral("إدارة متجر Hook — برنامج سطح المكتب"));
        ls->setObjectName("loginSub");
        brandCol->addWidget(ls);
        brandRow->addLayout(brandCol, 1);
        cl->addLayout(brandRow);
        cl->addSpacing(10);

        auto *l1 = new QLabel(QStringLiteral("اسم المستخدم أو الإيميل"));
        l1->setObjectName("fieldLabel");
        cl->addWidget(l1);
        loginId = new QLineEdit;
        loginId->setPlaceholderText(QStringLiteral("اكتب اسم المستخدم أو الإيميل"));
        loginId->setMinimumHeight(44);
        cl->addWidget(loginId);

        auto *l2 = new QLabel(QStringLiteral("الباسورد"));
        l2->setObjectName("fieldLabel");
        cl->addWidget(l2);
        loginPw = new QLineEdit;
        loginPw->setEchoMode(QLineEdit::Password);
        loginPw->setPlaceholderText(QStringLiteral("••••••••"));
        loginPw->setMinimumHeight(44);
        cl->addWidget(loginPw);
        connect(loginId, &QLineEdit::returnPressed, this, [this]() { loginPw->setFocus(); });
        connect(loginPw, &QLineEdit::returnPressed, this, [this]() { doLogin(); });

        loginRemember = new QCheckBox(QStringLiteral("خلّيني داخل (من غير ما أكتب الباسورد تاني)"));
        loginRemember->setChecked(true);
        cl->addWidget(loginRemember);

        loginErr = new QLabel;
        loginErr->setObjectName("loginErr");
        loginErr->setWordWrap(true);
        cl->addWidget(loginErr);

        loginBtn = new QPushButton(QStringLiteral("دخول"));
        loginBtn->setObjectName("primary");
        loginBtn->setMinimumHeight(46);
        loginBtn->setCursor(Qt::PointingHandCursor);
        connect(loginBtn, &QPushButton::clicked, this, [this]() { doLogin(); });
        cl->addWidget(loginBtn);

        auto *foot = new QHBoxLayout;
        foot->addWidget(makeLinkBtn(QStringLiteral("نسيت كلمة السر؟"), "/login/"));
        foot->addStretch(1);
        foot->addWidget(makeLinkBtn(QStringLiteral("فتح الموقع"), "/"));
        cl->addLayout(foot);

        auto *center = new QHBoxLayout;
        center->addStretch(1);
        center->addWidget(card);
        center->addStretch(1);
        lp->addLayout(center);
        lp->addStretch(1);
        stack->addWidget(loginPage);

        // ================= صفحة التطبيق =================
        appPage = new QWidget;
        appPage->setObjectName("appPage");
        auto *ap = new QVBoxLayout(appPage);
        ap->setContentsMargins(0, 0, 0, 0);
        ap->setSpacing(0);

        // --- الشريط العلوي ---
        auto *top = new QFrame;
        top->setObjectName("topbar");
        top->setFixedHeight(66);
        auto *tl = new QHBoxLayout(top);
        tl->setContentsMargins(16, 8, 16, 8);
        tl->setSpacing(10);
        auto *logo2 = new QLabel("H");
        logo2->setObjectName("logoSmall");
        logo2->setAlignment(Qt::AlignCenter);
        logo2->setFixedSize(38, 38);
        tl->addWidget(logo2);
        auto *bcol = new QVBoxLayout;
        bcol->setSpacing(0);
        auto *bt = new QLabel(QStringLiteral("Hook Admin"));
        bt->setObjectName("brandTitle");
        bcol->addWidget(bt);
        auto *bs = new QLabel(QStringLiteral("إدارة المتجر"));
        bs->setObjectName("brandSub");
        bcol->addWidget(bs);
        tl->addLayout(bcol);
        tl->addSpacing(10);
        netPill = new QLabel(QStringLiteral("● بيتصل..."));
        netPill->setObjectName("netPill");
        tl->addWidget(netPill);
        queuePill = new QLabel;
        queuePill->setObjectName("queuePill");
        queuePill->setVisible(false);
        tl->addWidget(queuePill);
        tl->addStretch(1);

        auto *linksBtn = new QPushButton(QStringLiteral("روابط الموقع ▾"));
        linksBtn->setCursor(Qt::PointingHandCursor);
        auto *menu = new QMenu(linksBtn);
        const QList<QPair<QString, QString>> links = {
            {QStringLiteral("لوحة التحكم"), "/dashboard/"},
            {QStringLiteral("الطلبات"), "/orders/"},
            {QStringLiteral("المنتجات والمخزون"), "/stock/"},
            {QStringLiteral("المالية"), "/finance/"},
            {QStringLiteral("الكوبونات"), "/coupons/"},
            {QStringLiteral("الشحن"), "/shipping/"},
            {QStringLiteral("التقييمات"), "/reviews/"},
            {QStringLiteral("الحسابات"), "/accounts/"},
            {QStringLiteral("المتجر"), "/"},
        };
        for (const auto &p : links) {
            QAction *a = menu->addAction(p.first);
            QString url = QString::fromLatin1(kSite) + p.second;
            connect(a, &QAction::triggered, this, [url]() { QDesktopServices::openUrl(QUrl(url)); });
        }
        linksBtn->setMenu(menu);
        tl->addWidget(linksBtn);

        auto *refreshBtn = new QPushButton(QStringLiteral("↻ تحديث"));
        refreshBtn->setCursor(Qt::PointingHandCursor);
        connect(refreshBtn, &QPushButton::clicked, this, [this]() {
            if (!demoMode) refresh(false);
            else toast(QStringLiteral("ده وضع تجريبي — البيانات مش من السيرفر"), false);
        });
        tl->addWidget(refreshBtn);

        auto *logoutBtn = new QPushButton(QStringLiteral("خروج"));
        logoutBtn->setObjectName("logoutBtn");
        logoutBtn->setCursor(Qt::PointingHandCursor);
        connect(logoutBtn, &QPushButton::clicked, this, [this]() { doLogout(); });
        tl->addWidget(logoutBtn);
        ap->addWidget(top);

        // --- بانر الطلب الجديد ---
        banner = new QFrame;
        banner->setObjectName("banner");
        banner->setVisible(false);
        auto *bl = new QHBoxLayout(banner);
        bl->setContentsMargins(16, 8, 16, 8);
        bl->setSpacing(10);
        bannerTxt = new QLabel;
        bannerTxt->setWordWrap(true);
        bl->addWidget(bannerTxt, 1);
        auto *openB = new QPushButton(QStringLiteral("افتح الطلب"));
        openB->setCursor(Qt::PointingHandCursor);
        connect(openB, &QPushButton::clicked, this, [this]() { openAlertOrder(); });
        bl->addWidget(openB);
        auto *closeB = new QPushButton(QStringLiteral("تم الاطلاع"));
        closeB->setObjectName("bannerClose");
        closeB->setCursor(Qt::PointingHandCursor);
        connect(closeB, &QPushButton::clicked, this, [this]() { banner->setVisible(false); });
        bl->addWidget(closeB);
        ap->addWidget(banner);

        // --- المحتوى ---
        auto *content = new QWidget;
        content->setObjectName("page");
        auto *cv = new QVBoxLayout(content);
        cv->setContentsMargins(20, 14, 20, 10);
        cv->setSpacing(10);

        auto *titleRow = new QHBoxLayout;
        auto *tc = new QVBoxLayout;
        tc->setSpacing(0);
        pageTitle = new QLabel(QStringLiteral("الطلبات"));
        pageTitle->setObjectName("pageTitle");
        tc->addWidget(pageTitle);
        auto *sub = new QLabel(QStringLiteral("طلبات المتجر مباشرة من Hook API — من غير متصفح"));
        sub->setObjectName("pageSub");
        tc->addWidget(sub);
        titleRow->addLayout(tc, 1);
        lastSyncLbl = new QLabel;
        lastSyncLbl->setObjectName("pageSub");
        titleRow->addWidget(lastSyncLbl);
        cv->addLayout(titleRow);

        // KPIs
        auto *kpiRow = new QHBoxLayout;
        kpiRow->setSpacing(10);
        const QStringList kLabels = {
            QStringLiteral("طلبات جديدة"), QStringLiteral("مستني تحديد الشحن"), QStringLiteral("مؤكدة"),
            QStringLiteral("خرجت للتوصيل"), QStringLiteral("قيمة الطلبات (المعروضة)"), QStringLiteral("متبقي تحصيله")
        };
        for (const QString &kl : kLabels) {
            auto *f = new QFrame;
            f->setObjectName("kpi");
            // نخلي الكروت تقدر تضيق بالتساوي عشان الصف ما يدفعش المحتوى بره الشاشة في وضع RTL
            f->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
            f->setMinimumWidth(0);
            auto *fl = new QVBoxLayout(f);
            fl->setContentsMargins(14, 10, 14, 10);
            fl->setSpacing(2);
            auto *l = new QLabel(kl);
            l->setObjectName("kpiLabel");
            l->setWordWrap(true);
            l->setMinimumWidth(0);
            auto *v = new QLabel("0");
            v->setObjectName("kpiValue");
            v->setWordWrap(true);
            v->setMinimumWidth(0);
            fl->addWidget(l);
            fl->addWidget(v);
            kpiRow->addWidget(f, 1);
            kpis.append(Kpi{l, v});
        }
        cv->addLayout(kpiRow);

        // التابات في صف لوحدها (عشان ما تدفعش المحتوى بره الشاشة)
        auto *tabsRow = new QHBoxLayout;
        tabsRow->setSpacing(6);
        tabGroup = new QButtonGroup(this);
        tabGroup->setExclusive(true);
        for (const QString &idv : tabIds()) {
            auto *b = new QPushButton;
            b->setObjectName("tab");
            b->setCheckable(true);
            b->setCursor(Qt::PointingHandCursor);
            tabGroup->addButton(b);
            tabsRow->addWidget(b);
            tabBtns.insert(idv, b);
            connect(b, &QPushButton::clicked, this, [this, idv]() {
                filter = idv;
                paintTabs();
                paintList();
            });
        }
        tabsRow->addStretch(1);
        cv->addLayout(tabsRow);

        // البحث + عدد المعروض في صف تحته
        auto *tools = new QHBoxLayout;
        tools->setSpacing(8);
        search = new QLineEdit;
        search->setPlaceholderText(QStringLiteral("بحث سريع: اسم، موبايل، رقم فاتورة، منتج... (Ctrl+K)"));
        search->setMinimumWidth(220);
        search->setMaximumWidth(620);
        search->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        search->setClearButtonEnabled(true);
        connect(search, &QLineEdit::textChanged, this, [this](const QString &) { paintList(); });
        tools->addWidget(search, 1);
        countLbl = new QLabel;
        countLbl->setObjectName("queueInfo");
        tools->addWidget(countLbl);
        tools->addStretch(1);
        cv->addLayout(tools);

        // رسالة التوست
        toastLbl = new QLabel;
        toastLbl->setObjectName("toast");
        toastLbl->setVisible(false);
        toastLbl->setWordWrap(true);
        cv->addWidget(toastLbl);
        toastTimer = new QTimer(this);
        toastTimer->setSingleShot(true);
        toastTimer->setInterval(3800);
        connect(toastTimer, &QTimer::timeout, this, [this]() { toastLbl->setVisible(false); });

        // قائمة الطلبات
        scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        listHost = new QWidget;
        listHost->setObjectName("listHost");
        listLay = new QVBoxLayout(listHost);
        listLay->setContentsMargins(0, 0, 4, 6);
        listLay->setSpacing(10);
        listLay->addStretch(1);
        scroll->setWidget(listHost);
        cv->addWidget(scroll, 1);

        ap->addWidget(content, 1);
        stack->addWidget(appPage);

        // اختصارات الكيبورد
        auto *scSearch = new QShortcut(QKeySequence("Ctrl+K"), this);
        connect(scSearch, &QShortcut::activated, this, [this]() { if (appPage->isVisible()) { search->setFocus(); search->selectAll(); } });
        auto *scFind = new QShortcut(QKeySequence("Ctrl+F"), this);
        connect(scFind, &QShortcut::activated, this, [this]() { if (appPage->isVisible()) { search->setFocus(); search->selectAll(); } });
    }

    // ---------- الرسائل ----------
    void toast(const QString &msg, bool bad)
    {
        toastLbl->setText(msg);
        if (bad) toastLbl->setStyleSheet("background-color:#fde3d9; color:#a32a10; border:1px solid #f3b3a4;");
        else toastLbl->setStyleSheet("background-color:#dff1e6; color:#145c37; border:1px solid #a9d8bd;");
        toastLbl->setVisible(true);
        toastTimer->start();
    }

    static QString errMsg(int st, const QJsonObject &d, const QJsonObject &raw, const QString &fallback)
    {
        auto pick = [&](const QJsonObject &o) -> QString {
            for (const char *k : {"error", "msg", "message"}) {
                QJsonValue v = o.value(k);
                if (v.isString() && !v.toString().isEmpty()) return v.toString();
            }
            return QString();
        };
        QString m = pick(d);
        if (m.isEmpty()) m = pick(raw);
        if (m.isEmpty() && st == 401) m = QStringLiteral("الجلسة انتهت — سجّل دخول تاني");
        if (m.isEmpty() && st == 403) m = QStringLiteral("الحساب ده مش من الإدارة أو مش مسموح له");
        return m.isEmpty() ? fallback : m;
    }

    // ---------- الدخول ----------
    void setLoginBusy(bool busy)
    {
        loginBtn->setEnabled(!busy);
        loginBtn->setText(busy ? QStringLiteral("بيدخل...") : QStringLiteral("دخول"));
    }

    void showLogin(const QString &msg)
    {
        stack->setCurrentWidget(loginPage);
        loginErr->setText(msg);
        if (!msg.isEmpty()) loginPw->clear();
        QSettings st("Hook", "HookAdmin");
        QString hint = st.value("token.hint").toString();
        if (loginId->text().isEmpty() && !hint.isEmpty()) loginId->setText(hint);
        if (loginId->text().isEmpty()) loginId->setFocus();
        else loginPw->setFocus();
    }

    void showApp()
    {
        stack->setCurrentWidget(appPage);
        paintAll();
    }

    void doLogin()
    {
        QString id = loginId->text().trimmed();
        QString pw = loginPw->text();
        if (id.isEmpty() || pw.isEmpty()) {
            loginErr->setText(QStringLiteral("اكتب اسم المستخدم والباسورد"));
            return;
        }
        remember = loginRemember->isChecked();
        QSettings st("Hook", "HookAdmin");
        if (remember) st.setValue("token.hint", id);
        else st.remove("token.hint");
        loginErr->clear();
        setLoginBusy(true);
        QJsonObject body;
        body["id"] = id;
        body["password"] = pw;
        body["remember"] = remember;
        api.call("/api/login", "POST", body, true, [this](int s, QJsonObject d, QJsonObject raw, bool netErr) {
            setLoginBusy(false);
            if (netErr) {
                loginErr->setText(QStringLiteral("مفيش اتصال بالإنترنت. اتأكد من الواي فاي وجرّب تاني."));
                return;
            }
            if (s >= 400) {
                loginErr->setText(errMsg(s, d, raw, QStringLiteral("بيانات الدخول غلط")));
                return;
            }
            if (truthy(d.value("twofa")) || truthy(raw.value("twofa")) || truthy(d.value("pending"))) {
                loginErr->setText(QStringLiteral("الحساب ده عليه تحقق بخطوتين. سجّل دخول من الموقع في المتصفح الأول، وبعدين ارجع هنا."));
                return;
            }
            QString tok = raw.value("token").toString();
            if (tok.isEmpty()) tok = d.value("token").toString();
            if (tok.isEmpty()) tok = d.value("user").toObject().value("token").toString();
            if (tok.isEmpty()) {
                loginErr->setText(QStringLiteral("السيرفر مرجّعش توكن دخول"));
                return;
            }
            api.setToken(tok, remember);
            loginPw->clear();
            setLoginBusy(true);
            initAfterLogin(false);
        });
    }

    void doLogout()
    {
        if (QMessageBox::question(this, QStringLiteral("تسجيل الخروج"), QStringLiteral("تحب تسجّل خروج؟")) != QMessageBox::Yes)
            return;
        if (!api.getToken().isEmpty() && !demoMode)
            api.call("/api/logout", "POST", QJsonObject(), false, [](int, QJsonObject, QJsonObject, bool) {});
        api.clearToken();
        user = QJsonObject();
        orders = QJsonArray();
        lastSync = 0;
        banner->setVisible(false);
        hasAlert = false;
        QSettings("Hook", "HookAdmin").remove("token.hint");
        loginPw->clear();
        showLogin(QString());
    }

    void sessionExpired()
    {
        api.clearToken();
        showLogin(QStringLiteral("الجلسة انتهت. سجّل دخول تاني."));
    }

    void initAfterLogin(bool offlineBoot)
    {
        api.call("/api/me", "GET", QJsonValue::Null, false, [this, offlineBoot](int s, QJsonObject d, QJsonObject raw, bool netErr) {
            if (netErr) {
                if (offlineBoot) tryOfflineBoot();
                else {
                    setLoginBusy(false);
                    QJsonObject c = loadCache();
                    if (!c.isEmpty() && c.contains("orders")) {
                        orders = c.value("orders").toArray();
                        lastSync = qint64(num(c.value("at")));
                        online = false;
                        booted = true;
                        showApp();
                        toast(QStringLiteral("مفيش نت — بنعرض آخر طلبات محفوظة"), true);
                    } else {
                        showLogin(QStringLiteral("مفيش اتصال بالإنترنت. اتأكد من الواي فاي وجرّب تاني."));
                    }
                }
                return;
            }
            if (s == 401 && !offlineBoot) {
                sessionExpired();
                return;
            }
            if (s == 403) {
                api.clearToken();
                setLoginBusy(false);
                showLogin(QStringLiteral("الحساب ده مش من الإدارة"));
                return;
            }
            if (s >= 400) {
                setLoginBusy(false);
                showLogin(errMsg(s, d, raw, QStringLiteral("مش قادر أدخل")));
                return;
            }
            user = d.value("user").toObject();
            Q_UNUSED(raw);
            refresh(!offlineBoot, [this](bool got) {
                setLoginBusy(false);
                if (got) showApp();
            });
        });
    }

    void tryOfflineBoot()
    {
        setLoginBusy(false);
        QJsonObject c = loadCache();
        if (!c.isEmpty() && c.contains("orders")) {
            orders = c.value("orders").toArray();
            lastSync = qint64(num(c.value("at")));
            online = false;
            booted = true;
            showApp();
            toast(QStringLiteral("مفيش نت — بنعرض آخر طلبات محفوظة"), true);
        } else {
            api.clearToken();
            showLogin(QStringLiteral("مفيش اتصال بالإنترنت. اتأكد من الواي فاي وجرّب تاني."));
        }
    }

    // ---------- جلب الطلبات ----------
    void refresh(bool silent, std::function<void(bool)> after = nullptr)
    {
        if (demoMode) { if (after) after(true); return; }
        if (syncing) { if (after) after(false); return; }
        if (api.getToken().isEmpty()) { if (after) after(false); return; }
        syncing = true;
        qint64 prevSync = lastSync;
        if (!prevSync) {
            QJsonObject c = loadCache();
            if (!c.isEmpty()) prevSync = qint64(num(c.value("at")));
        }
        api.call("/api/admin/stats", "GET", QJsonValue::Null, false,
                 [this, silent, prevSync, after](int s, QJsonObject d, QJsonObject raw, bool netErr) {
            syncing = false;
            if (netErr || s >= 500 || s == 408 || s == 429) {
                online = false;
                if (orders.isEmpty()) {
                    QJsonObject c = loadCache();
                    if (c.contains("orders")) {
                        orders = c.value("orders").toArray();
                        lastSync = qint64(num(c.value("at")));
                    }
                }
                paintNet();
                if (!silent && appPage->isVisible()) toast(QStringLiteral("مفيش اتصال — هنحاول تلقائيًا"), true);
                paintAll();
                if (after) after(!orders.isEmpty());
                return;
            }
            if (s == 401) {
                if (after) after(false);
                sessionExpired();
                return;
            }
            if (s == 403) {
                api.clearToken();
                if (after) after(false);
                showLogin(QStringLiteral("الحساب ده مش من الإدارة"));
                return;
            }
            if (s >= 400) {
                online = true;
                paintNet();
                if (!silent) toast(errMsg(s, d, raw, QStringLiteral("حصل خطأ")), true);
                if (after) after(false);
                return;
            }
            online = true;
            lastSync = QDateTime::currentMSecsSinceEpoch();
            orders = d.value("orders").toArray();
            saveCache();
            checkNewOrders(prevSync);
            paintAll();
            flushQueue();
            if (after) after(true);
        });
    }

    // ---------- الطلبات الجديدة ----------
    void checkNewOrders(qint64 prevSync)
    {
        QJsonArray news;
        for (const QJsonValue &v : orders) {
            QJsonObject o = v.toObject();
            if (o.value("status").toString() == "new") news.append(o);
        }
        QStringList seen = loadSeen();
        bool firstRun = !booted;
        booted = true;

        QStringList allIds;
        for (const QJsonValue &v : orders) allIds << jstr(v.toObject().value("id"));

        if (firstRun) {
            QStringList cur;
            for (const QString &x : seen) if (allIds.contains(x)) cur << x;
            for (const QString &x : allIds) if (!cur.contains(x)) cur << x;
            saveSeen(cur);
            // لو البرنامج كان مقفول ووصلت طلبات جديدة بعد آخر مزامنة محفوظة، ننبّه عليها
            if (prevSync > 0) {
                QJsonArray missed;
                for (const QJsonValue &v : news) {
                    QJsonObject o = v.toObject();
                    if (parseAt(o.value("at").toString()) > prevSync) missed.append(o);
                }
                if (!missed.isEmpty()) onFreshOrders(missed);
            }
            return;
        }
        QJsonArray fresh;
        for (const QJsonValue &v : news) {
            QJsonObject o = v.toObject();
            if (!seen.contains(jstr(o.value("id")))) fresh.append(o);
        }
        if (!fresh.isEmpty()) {
            QStringList keep;
            for (const QString &x : seen) if (allIds.contains(x)) keep << x;
            for (const QString &x : allIds) if (!keep.contains(x)) keep << x;
            saveSeen(keep);
            onFreshOrders(fresh);
        } else {
            QStringList keep;
            for (const QString &x : seen) if (allIds.contains(x)) keep << x;
            bool added = keep.size() != seen.size();
            for (const QString &x : allIds) {
                if (!keep.contains(x)) { keep << x; added = true; }
            }
            if (added) saveSeen(keep);
        }
    }

    void onFreshOrders(const QJsonArray &fresh)
    {
        QJsonObject first = fresh.at(0).toObject();
        QJsonObject sh = shipOf(first);
        alertOrder = first;
        hasAlert = true;
        QString who = jstr(sh.value("name"));
        if (who.isEmpty()) who = jstr(first.value("user"));
        if (who.isEmpty()) who = QStringLiteral("عميل");
        QString label;
        if (fresh.size() > 1) label = QStringLiteral("🔔 %1 طلبات جديدة! أولهم #%2 — %3 — %4").arg(fresh.size()).arg(invOf(first), who, money(num(first.value("total"))));
        else label = QStringLiteral("🔔 طلب جديد #%1 — %2 — %3").arg(invOf(first), who, money(num(first.value("total"))));
        bannerTxt->setText(label);
        banner->setVisible(true);
        playDing();
        startTitleFlash(fresh.size());
        pendingScrollId = jstr(first.value("id"));
        filter = (jstr(first.value("status")) == "new") ? "new" : "all";
        if (search) search->clear();
        paintAll();
    }

    void playDing()
    {
        auto playOnce = [this]() {
            if (!QFile::exists(QString::fromLatin1(kDing))) { QApplication::beep(); return; }
            if (!QProcess::startDetached("aplay", QStringList() << "-q" << QString::fromLatin1(kDing)))
                QApplication::beep();
        };
        playOnce();
        QTimer::singleShot(900, this, playOnce);
    }

    void startTitleFlash(int n)
    {
        flashN = n;
        flashTicks = 0;
        flashOn = true;
        setWindowTitle(QString("🔔 %1 طلب جديد!").arg(n));
        titleTimer->start();
    }

    void openAlertOrder()
    {
        if (!hasAlert) return;
        banner->setVisible(false);
        QJsonObject o = alertOrder;
        QString st = jstr(o.value("status"));
        filter = (st == "new" || st.isEmpty()) ? "new" : (tabIds().contains(st) ? st : "all");
        search->blockSignals(true);
        search->clear();
        search->blockSignals(false);
        pendingScrollId = jstr(o.value("id"));
        paintAll();
    }

    // ---------- تعديل حالة الطلب + طابور أوفلاين ----------
    void applyLocal(const QString &id, const QJsonObject &body)
    {
        for (int i = 0; i < orders.size(); ++i) {
            QJsonObject o = orders.at(i).toObject();
            if (jstr(o.value("id")) != id) continue;
            if (body.contains("status")) o["status"] = body.value("status");
            if (body.contains("paid") || body.contains("shipFee")) {
                QJsonObject ex = o.value("extra").toObject();
                if (body.contains("paid")) ex["paid"] = body.value("paid");
                if (body.contains("shipFee")) {
                    QJsonObject sh = ex.value("ship").toObject();
                    sh["fee"] = body.value("shipFee");
                    ex["ship"] = sh;
                }
                o["extra"] = ex;
            }
            orders[i] = o;
            return;
        }
    }

    static QString orderRoute(const QString &id)
    {
        return "/api/admin/orders/" + QString::fromLatin1(QUrl::toPercentEncoding(id));
    }

    void patchOrder(const QString &id, const QJsonObject &body, const QString &okMsg)
    {
        api.call(orderRoute(id), "PATCH", body, false, [this, id, body, okMsg](int s, QJsonObject d, QJsonObject raw, bool netErr) {
            if (netErr) {
                enqueue(id, body);
                applyLocal(id, body);
                online = false;
                paintNet();
                paintAll();
                toast(QStringLiteral("النت قطع — التعديل اتحفظ على الجهاز وهيتابع لوحده أول ما النت يرجع"), true);
                return;
            }
            if (s < 400) {
                applyLocal(id, body);
                online = true;
                lastSync = QDateTime::currentMSecsSinceEpoch();
                paintNet();
                paintAll();
                if (!okMsg.isEmpty()) toast(okMsg, false);
                QTimer::singleShot(600, this, [this]() { refresh(true); });
            } else {
                toast(errMsg(s, d, raw, QStringLiteral("التعديل مش مقبول")), true);
            }
        });
    }

    void enqueue(const QString &id, const QJsonObject &body)
    {
        QJsonArray q = loadQueue();
        QJsonArray out;
        for (const QJsonValue &v : q) {
            QJsonObject it = v.toObject();
            if (jstr(it.value("id")) == id) continue;
            out.append(it);
        }
        QJsonObject item;
        item["id"] = id;
        item["body"] = body;
        item["at"] = double(QDateTime::currentMSecsSinceEpoch());
        out.append(item);
        saveQueue(out);
        paintQueue();
    }

    void flushQueue()
    {
        if (demoMode) return;
        QJsonArray q = loadQueue();
        if (q.isEmpty() || !online || queueBusy) { paintQueue(); return; }
        queueBusy = true;
        QJsonObject item = q.at(0).toObject();
        QString id = jstr(item.value("id"));
        QJsonObject body = item.value("body").toObject();
        double at = num(item.value("at"));
        api.call(orderRoute(id), "PATCH", body, false, [this, id, body, at](int s, QJsonObject d, QJsonObject raw, bool netErr) {
            queueBusy = false;
            if (netErr) {
                online = false;
                paintNet();
                return;
            }
            if (s < 400 || (s >= 400 && s < 500 && s != 408 && s != 429)) {
                QJsonArray q = loadQueue();
                QJsonArray rest;
                for (const QJsonValue &v : q) {
                    QJsonObject it = v.toObject();
                    if (jstr(it.value("id")) == id && qAbs(num(it.value("at")) - at) < 1.0) continue;
                    rest.append(it);
                }
                saveQueue(rest);
                paintQueue();
                if (s < 400) {
                    applyLocal(id, body);
                    QJsonObject ob;
                    for (const QJsonValue &v : orders) {
                        QJsonObject o = v.toObject();
                        if (jstr(o.value("id")) == id) { ob = o; break; }
                    }
                    QString st = jstr(body.value("status"));
                    toast(QStringLiteral("اتنفذ تعديل مستني: ") + (ob.isEmpty() ? statusName(st) : statusName(st)), false);
                    paintAll();
                    QTimer::singleShot(500, this, [this]() { refresh(true); });
                } else {
                    toast(QStringLiteral("تعديل مستني اترفض: ") + errMsg(s, d, raw, QString()), true);
                }
                QTimer::singleShot(400, this, [this]() { flushQueue(); });
            } else {
                QTimer::singleShot(6000, this, [this]() { flushQueue(); });
            }
        });
    }

    // ---------- رسم الحالة ----------
    void paintNet()
    {
        if (demoMode) {
            netPill->setText(QStringLiteral("● وضع تجريبي — بيانات تجريبية"));
            netPill->setStyleSheet("background-color:#8a5a00; color:#fffdef;");
            lastSyncLbl->setText(QStringLiteral("وضع تجريبي"));
            return;
        }
        if (!online) {
            netPill->setText(lastSync > 0 ? (QStringLiteral("● أوفلاين — آخر مزامنة ") + timeOnly(lastSync)) : QStringLiteral("● أوفلاين"));
            netPill->setStyleSheet("background-color:#7a2f1c; color:#fffdef;");
        } else {
            netPill->setText(lastSync > 0 ? (QStringLiteral("● متصل • آخر مزامنة ") + timeOnly(lastSync)) : QStringLiteral("● متصل"));
            netPill->setStyleSheet("background-color:#1c6b45; color:#fffdef;");
        }
        lastSyncLbl->setText(lastSync > 0 ? (QStringLiteral("آخر مزامنة: ") + timeOnly(lastSync)) : QStringLiteral("لسه ما اتزامنش"));
        paintQueue();
    }

    void paintQueue()
    {
        int n = loadQueue().size();
        queuePill->setText(QString("تعديلات مستنية المزامنة: %1").arg(n));
        queuePill->setVisible(n > 0);
    }

    void paintKpis()
    {
        QHash<QString, int> c;
        c["all"] = orders.size();
        double value = 0, due = 0;
        for (const QJsonValue &v : orders) {
            QJsonObject o = v.toObject();
            QString st = jstr(o.value("status"));
            if (st.isEmpty()) st = "new";
            c[st] += 1;
            if (st != "cancelled") {
                value += num(o.value("total"));
                due += dueOf(o);
            }
        }
        const QStringList vals = {
            QString::number(c.value("new")), QString::number(c.value("post")), QString::number(c.value("confirmed")),
            QString::number(c.value("out")), money(value), money(due)
        };
        for (int i = 0; i < kpis.size() && i < vals.size(); ++i) {
            kpis[i].value->setText(vals.at(i));
            bool hot = (i == 0 && c.value("new") > 0);
            kpis[i].value->setStyleSheet(hot ? "color:#fe502d;" : "");
        }
    }

    void paintTabs()
    {
        QHash<QString, int> c;
        c["all"] = orders.size();
        for (const QJsonValue &v : orders) {
            QString st = jstr(v.toObject().value("status"));
            if (st.isEmpty()) st = "new";
            c[st] += 1;
        }
        for (const QString &idv : tabIds()) {
            QPushButton *b = tabBtns.value(idv);
            if (!b) continue;
            QSignalBlocker block(b);
            b->setText(QString("%1  (%2)").arg(statusName(idv)).arg(c.value(idv)));
            b->setChecked(filter == idv);
        }
    }

    void clearList()
    {
        while (QLayoutItem *it = listLay->takeAt(0)) {
            if (QWidget *w = it->widget()) {
                w->hide();
                w->deleteLater();
            }
            delete it;
        }
    }

    void paintList()
    {
        int keepScroll = scroll->verticalScrollBar()->value();
        clearList();
        QString q = search->text().trimmed().toLower();
        QVector<QJsonObject> list;
        for (const QJsonValue &v : orders) {
            QJsonObject o = v.toObject();
            QString st = jstr(o.value("status"));
            if (st.isEmpty()) st = "new";
            if (filter != "all" && st != filter) continue;
            if (!q.isEmpty()) {
                QString blob = QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact)).toLower();
                if (!blob.contains(q)) continue;
            }
            list.append(o);
        }
        std::sort(list.begin(), list.end(), [](const QJsonObject &a, const QJsonObject &b) {
            return parseAt(a.value("at").toString()) > parseAt(b.value("at").toString());
        });
        countLbl->setText(QString("معروض: %1").arg(list.size()));

        if (list.isEmpty()) {
            QString msg;
            if (orders.isEmpty()) {
                msg = online ? QStringLiteral("لسه مفيش طلبات محمّلة.\nأول ما عميل يطلب هتلاقي الطلب هنا فورًا مع صوت تنبيه.")
                             : QStringLiteral("مفيش اتصال بالإنترنت حاليًا — هنعرض الطلبات المحفوظة أول ما النت يرجع.");
            } else if (!q.isEmpty()) {
                msg = QStringLiteral("مفيش نتايج للبحث «%1» في %2.").arg(search->text().trimmed(), filter == "all" ? QStringLiteral("كل الطلبات") : QStringLiteral("قسم «") + statusName(filter) + QStringLiteral("»"));
            } else {
                msg = QStringLiteral("مفيش طلبات في قسم «%1» حاليًا.").arg(statusName(filter));
            }
            auto *empty = new QLabel(msg);
            empty->setObjectName("emptyBox");
            empty->setAlignment(Qt::AlignCenter);
            empty->setWordWrap(true);
            listLay->addWidget(empty);
            auto *row = new QHBoxLayout;
            row->addStretch(1);
            auto *b = new QPushButton(q.isEmpty() ? QStringLiteral("اعرض كل الطلبات") : QStringLiteral("ابحث في كل الطلبات"));
            b->setObjectName("ghost");
            b->setCursor(Qt::PointingHandCursor);
            connect(b, &QPushButton::clicked, this, [this]() {
                filter = "all";
                paintTabs();
                paintList();
            });
            row->addWidget(b);
            row->addStretch(1);
            listLay->addLayout(row);
            listLay->addStretch(1);
            return;
        }

        OrderCard *scrollCard = nullptr;
        for (const QJsonObject &o : list) {
            auto *card = new OrderCard(o);
            card->onStatus = [this](const QString &id, const QString &st) {
                QJsonObject o;
                for (const QJsonValue &v : orders) {
                    if (jstr(v.toObject().value("id")) == id) { o = v.toObject(); break; }
                }
                QJsonObject body;
                body["status"] = st;
                patchOrder(id, body, QStringLiteral("حالة الطلب #%1 بقت: %2").arg(invOf(o), statusName(st)));
            };
            card->onInvoice = [this](const QString &id) {
                for (const QJsonValue &v : orders) {
                    if (jstr(v.toObject().value("id")) == id) { printDoc(false, v.toObject(), QString(), true); return; }
                }
            };
            card->onLabel = [this](const QString &id) {
                for (const QJsonValue &v : orders) {
                    if (jstr(v.toObject().value("id")) == id) { printDoc(true, v.toObject(), QString(), true); return; }
                }
            };
            card->onNotify = [this](const QString &msg) { toast(msg, false); };
            listLay->addWidget(card);
            if (!pendingScrollId.isEmpty() && card->orderId() == pendingScrollId) scrollCard = card;
        }
        listLay->addStretch(1);

        if (scrollCard) {
            pendingScrollId.clear();
            OrderCard *sc = scrollCard;
            QTimer::singleShot(80, this, [this, sc]() {
                scroll->ensureWidgetVisible(sc, 0, 60);
                sc->flash();
            });
        } else {
            QTimer::singleShot(0, this, [this, keepScroll]() {
                scroll->verticalScrollBar()->setValue(keepScroll);
            });
        }
    }

    void paintAll()
    {
        paintKpis();
        paintTabs();
        paintList();
        paintNet();
    }

    // ============================ الطباعة: فاتورة + بوليصة شحن PDF ============================

    static QString safeName(const QString &s)
    {
        QString o;
        for (const QChar &c : s) {
            if (c.isLetterOrNumber() || c == '-' || c == '_') o += c;
            else o += '_';
        }
        if (o.isEmpty()) o = "order";
        return o;
    }

    static QString headHtml(const QString &docTitle, const QString &inv)
    {
        return QString(
            "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\"><tr>"
            "<td width=\"55%\" valign=\"middle\"><span style=\"font-size:24pt;font-weight:900;color:#fe502d;\">H</span>"
            "&nbsp;<span style=\"font-size:17pt;font-weight:900;color:#1d1d1b;\">Hook</span>"
            "<span style=\"font-size:9pt;color:#6b6455;\">&nbsp; Catch The Attention</span></td>"
            "<td width=\"45%\" align=\"left\" valign=\"middle\"><span style=\"font-size:18pt;font-weight:900;color:#fe502d;\">%1</span><br>"
            "<span style=\"font-size:9.5pt;color:#6b6455;\">رقم الفاتورة: <b dir=\"ltr\">#%2</b></span></td>"
            "</tr></table><hr color=\"#fe502d\" size=\"3\">").arg(esc(docTitle), esc(inv));
    }

    static QString buildInvoiceHtml(const QJsonObject &o)
    {
        QJsonObject ex = o.value("extra").toObject();
        QJsonObject sh = shipOf(o);
        QJsonArray its = itemsOf(o);
        QString inv = invOf(o);
        bool hasPrice = false;
        for (const QJsonValue &v : its) {
            double p;
            if (itemPrice(v.toObject(), p)) { hasPrice = true; break; }
        }
        QString rows;
        for (int n = 0; n < its.size(); ++n) {
            QJsonObject i = its.at(n).toObject();
            double price = 0;
            bool hp = itemPrice(i, price);
            QStringList opt;
            for (const char *k : {"color", "size", "opt", "variant"}) {
                QString s = jstr(i.value(k));
                if (!s.isEmpty()) opt << s;
            }
            QString sub;
            if (!opt.isEmpty()) sub += QString("<div style=\"color:#6b6455;font-size:8.5pt;\">%1</div>").arg(esc(opt.join(" / ")));
            QString sku = jstr(i.value("sku"));
            if (!sku.isEmpty()) sub += QString("<div style=\"color:#6b6455;font-size:8pt;\" dir=\"ltr\">%1</div>").arg(esc(sku));
            rows += QString("<tr><td width=\"6%\">%1</td><td width=\"%5%\">%2%3</td><td width=\"12%\" align=\"center\">%4</td>").arg(n + 1).arg(esc(itemName(i)), sub, fmtNum(qtyOf(i))).arg(hasPrice ? 42 : 70);
            if (hasPrice) {
                if (hp) rows += QString("<td width=\"20%\" align=\"left\">%1</td><td width=\"20%\" align=\"left\">%2</td>").arg(money(price), money(price * qtyOf(i)));
                else rows += "<td width=\"20%\"></td><td width=\"20%\"></td>";
            }
            rows += "</tr>";
        }
        if (rows.isEmpty()) rows = QString("<tr><td colspan=\"5\" style=\"color:#6b6455;\">مفيش تفاصيل أصناف</td></tr>");

        double sub = ex.contains("subtotal") ? num(ex.value("subtotal")) : num(o.value("total")) - num(sh.value("fee")) + num(ex.value("discount"));
        double paid = num(ex.value("paid"));
        double total = num(o.value("total"));
        double due = dueOf(o);
        double disc = num(ex.value("discount"));
        double fee = num(sh.value("fee"));

        QString th = "<tr><th width=\"6%\" align=\"right\">#</th><th align=\"right\">الصنف</th><th width=\"12%\" align=\"center\">الكمية</th>";
        if (hasPrice) th += "<th width=\"20%\" align=\"left\">السعر</th><th width=\"20%\" align=\"left\">الإجمالي</th>";
        th += "</tr>";

        QString tot;
        auto totRow = [&tot](const QString &l, const QString &v, const char *style) {
            tot += QString("<tr><td width=\"60%\" style=\"font-size:10.5pt;%2\">%1</td><td width=\"40%\" align=\"left\" style=\"font-size:10.5pt;%2\">%3</td><td></td></tr>").arg(esc(l), QString::fromLatin1(style), esc(v));
        };
        totRow(QStringLiteral("إجمالي المنتجات"), money(sub), "");
        if (disc != 0) totRow(QStringLiteral("الخصم"), "- " + money(disc), "color:#fe502d;");
        totRow(QStringLiteral("الشحن"), money(fee), "");
        totRow(QStringLiteral("الإجمالي"), money(total), "font-weight:900;font-size:12pt;color:#1d1d1b;");
        totRow(QStringLiteral("المدفوع"), money(paid), "");
        totRow(QStringLiteral("المتبقي"), money(due), "font-weight:900;color:#fe502d;");

        QString cust = esc(jstr(sh.value("name")));
        if (cust.isEmpty()) cust = esc(jstr(o.value("user")));
        if (cust.isEmpty()) cust = QStringLiteral("عميل");
        QString meta = cust;
        QString phone = jstr(sh.value("phone"));
        if (!phone.isEmpty()) meta += "<br><span dir=\"ltr\">" + esc(phone) + "</span>";
        QString loc = locOf(sh);
        if (!loc.isEmpty()) meta += "<br>" + esc(loc);
        QString addr = jstr(sh.value("address"));
        if (!addr.isEmpty()) meta += "<br>" + esc(addr);
        QString floor = jstr(sh.value("floor")), apt = jstr(sh.value("apt"));
        if (!floor.isEmpty() || !apt.isEmpty()) {
            QStringList fp;
            if (!floor.isEmpty()) fp << QStringLiteral("دور ") + floor;
            if (!apt.isEmpty()) fp << QStringLiteral("شقة ") + apt;
            meta += "<br>" + esc(fp.join(" - "));
        }
        QString orderMeta = QStringLiteral("التاريخ: ") + esc(whenText(jstr(o.value("at")))) + QStringLiteral("<br>طريقة الدفع: ") + esc(payName(ex));
        if (truthy(ex.value("pickup"))) orderMeta += QStringLiteral("<br>استلام من الفرع");
        QString notes = jstr(sh.value("notes"));
        QString noteHtml;
        if (!notes.isEmpty())
            noteHtml += QString("<br><br><table width=\"100%\" cellspacing=\"0\" cellpadding=\"8\" style=\"background-color:#fffdef;border:1px solid #eadfce;\"><tr><td style=\"font-size:9.5pt;\"><b>ملاحظات:</b> %1</td></tr></table>").arg(esc(notes));
        noteHtml += QString("<br><br><table width=\"100%\" cellspacing=\"0\" cellpadding=\"8\" style=\"background-color:#fffdef;border:1px solid #eadfce;\"><tr><td style=\"font-size:9.5pt;\">شكرًا لتعاملك مع Hook! للاستفسار عن الطلب اذكر رقم الفاتورة <b dir=\"ltr\">#%1</b>.</td></tr></table>").arg(esc(inv));

        return QString(
            "<html><head><meta charset=\"utf-8\"><style>"
            "body{font-family:'Noto Sans Arabic';color:#1d1d1b;font-size:10pt;}"
            "th{background-color:#fff4e8;color:#1d1d1b;text-align:right;font-size:9.5pt;padding:6px;}"
            "td{padding:6px;font-size:10pt;}"
            "</style></head><body dir=\"rtl\">%1"
            "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"6\"><tr>"
            "<td width=\"55%\" valign=\"top\"><b style=\"font-size:11pt;\">العميل</b><div style=\"color:#6b6455;font-size:9.5pt;line-height:150%;\">%2</div></td>"
            "<td width=\"45%\" valign=\"top\"><b style=\"font-size:11pt;\">بيانات الطلب</b><div style=\"color:#6b6455;font-size:9.5pt;line-height:150%;\">%3</div></td>"
            "</tr></table>"
            "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\" style=\"border-top:2px solid #fe502d;\"><tr><td></td></tr></table>"
            "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"4\">%4<tbody>%5</tbody></table>"
            "<br><table width=\"100%\" cellspacing=\"0\" cellpadding=\"4\">%6</table>%7"
            "<br><br><p align=\"center\" style=\"color:#6b6455;font-size:8.5pt;\">Hook — Catch The Attention · hook-agency-eg.github.io/-</p>"
            "</body></html>")
            .arg(headHtml(QStringLiteral("فاتورة"), inv), meta, orderMeta, th, rows, tot, noteHtml);
    }

    static QString buildLabelHtml(const QJsonObject &o)
    {
        QJsonObject ex = o.value("extra").toObject();
        QJsonObject sh = shipOf(o);
        QJsonArray its = itemsOf(o);
        QString inv = invOf(o);
        int pieces = 0;
        QStringList names;
        for (const QJsonValue &v : its) {
            QJsonObject i = v.toObject();
            pieces += int(qtyOf(i));
            names << itemName(i) + " ×" + fmtNum(qtyOf(i));
        }
        double due = dueOf(o);
        bool cod = jstr(ex.value("pay")) == "cod";
        double collect = (cod || due > 0) ? due : 0;

        QString cname = jstr(sh.value("name"));
        if (cname.isEmpty()) cname = jstr(o.value("user"));
        if (cname.isEmpty()) cname = QStringLiteral("عميل");
        QString phone = jstr(sh.value("phone"));
        if (phone.isEmpty()) phone = QStringLiteral("—");
        QString loc = locOf(sh);
        QString addr = jstr(sh.value("address"));
        QString floor = jstr(sh.value("floor")), apt = jstr(sh.value("apt"));
        QString notes = jstr(sh.value("notes"));

        QString collectBg = collect > 0 ? "#fe502d" : "#fffdef";
        QString collectFg = collect > 0 ? "#fffdef" : "#1d1d1b";
        QString collectLbl = collect > 0 ? QStringLiteral("المطلوب تحصيله (دفع عند الاستلام)") : QStringLiteral("مدفوع بالكامل — لا يُحصّل شيء");

        QString body;
        body += QString("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\" style=\"border:3px solid #1d1d1b;\"><tr><td style=\"padding:14px;\">");
        body += QString("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"4\"><tr>"
                        "<td width=\"60%\" valign=\"middle\"><span style=\"font-size:24pt;font-weight:900;color:#fe502d;\">H</span>&nbsp;"
                        "<span style=\"font-size:16pt;font-weight:900;\">Hook</span><br><span style=\"font-size:9pt;color:#6b6455;\">بوليصة شحن</span></td>"
                        "<td width=\"40%\" align=\"left\" valign=\"middle\"><span style=\"font-size:9pt;color:#6b6455;\">رقم الفاتورة</span><br>"
                        "<span style=\"font-size:20pt;font-weight:900;\" dir=\"ltr\">#%1</span></td></tr></table>"
                        "<hr color=\"#fe502d\" size=\"3\">").arg(esc(inv));
        body += QStringLiteral("<div style=\"font-size:9pt;color:#6b6455;\">المُرسل</div>"
                               "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"2\"><tr><td style=\"font-weight:bold;\">Hook — المتجر الإلكتروني</td>"
                               "<td align=\"left\">%1</td></tr></table>").arg(esc(whenText(jstr(o.value("at")))));
        body += QStringLiteral("<div style=\"font-size:9pt;color:#6b6455;margin-top:8px;\">المُستلم</div>");
        body += QString("<div style=\"font-size:19pt;font-weight:900;\">%1</div>").arg(esc(cname));
        body += QString("<div style=\"font-size:22pt;font-weight:900;\" dir=\"ltr\" align=\"right\">%1</div>").arg(esc(phone));
        QString addrHtml = QStringLiteral("<div style=\"font-size:12pt;font-weight:bold;line-height:150%;\">");
        if (!loc.isEmpty()) addrHtml += esc(loc) + "<br>";
        if (!addr.isEmpty()) addrHtml += esc(addr);
        addrHtml += "</div>";
        body += addrHtml;
        if (!floor.isEmpty() || !apt.isEmpty()) {
            QStringList fp;
            if (!floor.isEmpty()) fp << QStringLiteral("الدور: ") + floor;
            if (!apt.isEmpty()) fp << QStringLiteral("الشقة: ") + apt;
            body += QString("<div style=\"font-size:11pt;font-weight:bold;\">%1</div>").arg(esc(fp.join("   ·   ")));
        }
        if (!notes.isEmpty())
            body += QString("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"6\" style=\"background-color:#fffdef;\"><tr><td style=\"font-size:9.5pt;\"><b>ملاحظات:</b> %1</td></tr></table>").arg(esc(notes));

        body += QStringLiteral("<br><table width=\"100%\" cellspacing=\"0\" cellpadding=\"6\"><tr>");
        body += QString("<td width=\"55%\" valign=\"top\" style=\"border:1px dashed #1d1d1b;\"><div style=\"font-size:8.5pt;color:#6b6455;\">المحتوى</div>"
                        "<div style=\"font-weight:bold;font-size:10pt;\">%1</div>"
                        "<div style=\"font-size:9pt;color:#6b6455;\">%2 صنف · %3 قطعة</div></td>")
                    .arg(esc(names.isEmpty() ? QStringLiteral("—") : names.join(" + "))).arg(its.size()).arg(pieces);
        body += QString("<td width=\"45%\" valign=\"top\" style=\"background-color:%1;border:1px solid #1d1d1b;\"><div style=\"font-size:8.5pt;color:%2;\">%3</div>"
                        "<div style=\"font-size:18pt;font-weight:900;color:%2;\">%4</div></td>")
                    .arg(collectBg, collectFg, collectLbl, esc(collect > 0 ? money(collect) : money(0)));
        body += QStringLiteral("</tr></table>");

        body += QStringLiteral("<br><table width=\"100%\" cellspacing=\"0\" cellpadding=\"4\"><tr>"
                               "<td width=\"60%\" style=\"font-size:9pt;color:#6b6455;line-height:170%;\">توقيع المستلم: ____________________<br>توقيع المندوب: ____________________</td>"
                               "<td width=\"40%\" align=\"left\" valign=\"bottom\"><span style=\"font-family:monospace;font-size:9pt;border:1px solid #1d1d1b;padding:5px;\" dir=\"ltr\">%1</span></td>"
                               "</tr></table>").arg(esc(safeName(jstr(o.value("id"))).right(18)));

        body += QStringLiteral("</td></tr></table>");

        return QString(
            "<html><head><meta charset=\"utf-8\"><style>"
            "body{font-family:'Noto Sans Arabic';color:#1d1d1b;font-size:10pt;}"
            "</style></head><body dir=\"rtl\">%1</body></html>").arg(body);
    }

    void printDoc(bool label, const QJsonObject &o, const QString &dirOverride, bool openViewer)
    {
        QString inv = invOf(o);
        QString html = label ? buildLabelHtml(o) : buildInvoiceHtml(o);
        QString title = (label ? QStringLiteral("بوليصة شحن #") : QStringLiteral("فاتورة #")) + inv;
        QString dir = dirOverride.isEmpty()
                          ? (QDir::homePath() + "/Hook/" + (label ? "labels" : "invoices"))
                          : dirOverride;
        QDir().mkpath(dir);
        QString path = QString("%1/%2-%3.pdf").arg(dir, label ? "label" : "invoice", safeName(inv));
        {
            QPdfWriter writer(path);
            writer.setPageSize(QPageSize(QPageSize::A4));
            writer.setPageMargins(QMarginsF(10, 10, 10, 10), QPageLayout::Millimeter);
            writer.setResolution(150);
            writer.setTitle(title);
            QTextDocument doc;
            doc.setDefaultFont(QFont("Noto Sans Arabic", 10));
            doc.setHtml(html);
            doc.print(&writer);
        }
        if (!QFile::exists(path)) {
            if (appPage->isVisible()) toast(QStringLiteral("مقدرتش أحفظ ملف الطباعة"), true);
            return;
        }
        if (openViewer) {
            if (QFile::exists("/usr/bin/qpdfview")) QProcess::startDetached("qpdfview", QStringList() << path);
            else if (!QProcess::startDetached("xdg-open", QStringList() << path)) QDesktopServices::openUrl(QUrl::fromLocalFile(path));
            toast(QStringLiteral("اتحفظت واتفتحت للطباعة: ") + path, false);
        }
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("HookAdmin");
    QApplication::setApplicationDisplayName("Hook Admin");
    QApplication::setOrganizationName("Hook");
    QApplication::setStyle("Fusion");
    QFont f("Noto Sans Arabic");
    f.setPointSizeF(10.5);
    QApplication::setFont(f);

    MainWindow w;
    w.setLayoutDirection(Qt::RightToLeft);
    w.show();
    return app.exec();
}

