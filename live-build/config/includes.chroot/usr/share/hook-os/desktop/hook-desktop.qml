// Hook OS - Hook Desktop
// ودجتس سطح المكتب: ساعة كبيرة + تاريخ + طقس + حالة الجهاز (معالج/رام/بطارية/واي فاي)
// بتشتغل فوق خلفية النظام بشفافية للماوس، بألوان هوك (كريمي/برتقالي) ووضع غامق.
import QtQuick
import QtQml
import QtQuick.Window
import QtQuick.Layouts
import Qt.labs.settings

Window {
    id: root
    visible: true
    x: 0
    y: 0
    width: Screen.width
    height: Screen.height
    title: "Hook Desktop"
    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnBottomHint | Qt.WindowTransparentForInput | Qt.WindowDoesNotAcceptFocus
    color: "transparent"

    // ---- الإعدادات (بتتقرأ من باراميترات hook-desktop) ----
    property string theme: "light"
    property string lang: "ar"
    property string infoUrl: ""
    property bool dark: theme === "dark"
    property bool ar: lang !== "en"

    readonly property color orange: "#fe502d"
    readonly property color orangeSoft: "#ff7a55"
    readonly property color ink: dark ? "#fffdef" : "#1d1d1b"
    readonly property color subInk: dark ? "#cfe6df" : "#6b6455"
    // كروت معتمة (مش شفافة) عشان لوجو الخلفية ما يبانش من وراها
    readonly property color cardBg: dark ? "#0c3a36" : "#fffdf4"
    readonly property color cardLine: dark ? Qt.rgba(1.0, 0.992, 0.937, 0.18) : Qt.rgba(0.996, 0.314, 0.176, 0.26)
    readonly property color trackBg: dark ? Qt.rgba(1.0, 0.992, 0.937, 0.16) : Qt.rgba(0.114, 0.114, 0.106, 0.10)
    readonly property string fontFam: "Noto Sans Arabic"

    // ---- الوقت والتاريخ ----
    property date now: new Date()
    property string clockText: Qt.formatDateTime(now, "hh:mm")
    property var dayNamesAr: ["الأحد", "الاثنين", "الثلاثاء", "الأربعاء", "الخميس", "الجمعة", "السبت"]
    property var monthNamesAr: ["يناير", "فبراير", "مارس", "أبريل", "مايو", "يونيو", "يوليو", "أغسطس", "سبتمبر", "أكتوبر", "نوفمبر", "ديسمبر"]
    property var dayNamesEn: ["Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"]
    property var monthNamesEn: ["January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"]

    function dateLine() {
        var d = now
        if (ar)
            return dayNamesAr[d.getDay()] + "، " + d.getDate() + " " + monthNamesAr[d.getMonth()] + " " + d.getFullYear()
        return dayNamesEn[d.getDay()] + ", " + d.getDate() + " " + monthNamesEn[d.getMonth()] + " " + d.getFullYear()
    }

    function hijriLine() {
        try {
            var loc = ar ? "ar-SA-u-ca-islamic-umalqura" : "en-US-u-ca-islamic-umalqura"
            return new Intl.DateTimeFormat(loc, { day: "numeric", month: "long", year: "numeric" }).format(now)
        } catch (e) {
            return ""
        }
    }

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: root.now = new Date()
    }

    // ---- معلومات الجهاز (من hook-sysinfo) ----
    property var sys: ({})
    property int cpu: sys.cpu !== undefined ? sys.cpu : 0
    property int mem: sys.mem !== undefined ? sys.mem : 0
    property string memUsed: sys.memused !== undefined ? String(sys.memused) : "—"
    property string memTotal: sys.memtotal !== undefined ? String(sys.memtotal) : "—"
    property int batt: sys.batt !== undefined ? sys.batt : -1
    property bool charging: sys.charging === 1 || sys.charging === true
    property string wifi: sys.wifi !== undefined ? String(sys.wifi) : ""
    property string ip: sys.ip !== undefined ? String(sys.ip) : ""
    property int vol: sys.vol !== undefined ? sys.vol : -1
    property bool muted: sys.muted === 1 || sys.muted === true
    property int bright: sys.bright !== undefined ? sys.bright : -1

    function loadSys() {
        if (!infoUrl)
            return
        var x = new XMLHttpRequest()
        x.open("GET", infoUrl + "?t=" + Date.now(), true)
        x.onreadystatechange = function () {
            if (x.readyState === 4 && x.status === 200) {
                try {
                    root.sys = JSON.parse(x.responseText)
                } catch (e) {
                }
            }
        }
        x.send()
    }

    Timer {
        interval: 2000
        running: root.infoUrl !== ""
        repeat: true
        triggeredOnStart: true
        onTriggered: root.loadSys()
    }

    // ---- الطقس (Open-Meteo - القاهرة، من غير مفتاح API) ----
    Settings {
        id: weatherStore
        category: "weather"
        property real temp: -999
        property string cond: ""
        property double at: 0
    }

    property bool weatherOk: weatherStore.temp > -100
    property bool weatherFresh: (Date.now() - weatherStore.at) < 3 * 3600 * 1000

    function weatherText(c) {
        if (c === 0) return ar ? "صافي" : "Clear"
        if (c === 1) return ar ? "صافي غالبًا" : "Mostly clear"
        if (c === 2) return ar ? "غائم جزئيًا" : "Partly cloudy"
        if (c === 3) return ar ? "غائم" : "Overcast"
        if (c === 45 || c === 48) return ar ? "ضباب" : "Fog"
        if (c >= 51 && c <= 57) return ar ? "رذاذ خفيف" : "Drizzle"
        if (c >= 61 && c <= 67) return ar ? "مطر" : "Rain"
        if (c >= 71 && c <= 77) return ar ? "ثلج" : "Snow"
        if (c >= 80 && c <= 82) return ar ? "زخات مطر" : "Rain showers"
        if (c >= 95) return ar ? "عواصف رعدية" : "Thunderstorm"
        return ar ? "متقلب" : "Variable"
    }

    function weatherGlyph(c) {
        if (c === 0 || c === 1) return "☀"
        if (c === 2) return "⛅"
        if (c === 3) return "☁"
        if (c === 45 || c === 48) return "≋"
        if (c >= 51 && c <= 67) return "☂"
        if (c >= 71 && c <= 77) return "❄"
        if (c >= 80 && c <= 82) return "☂"
        if (c >= 95) return "⚡"
        return "☁"
    }

    property string weatherCond: weatherStore.cond
    property string weatherGlyphText: "☀"

    function loadWeather() {
        var x = new XMLHttpRequest()
        x.open("GET", "https://api.open-meteo.com/v1/forecast?latitude=30.0444&longitude=31.2357&current=temperature_2m,weather_code&timezone=Africa%2FCairo", true)
        x.onreadystatechange = function () {
            if (x.readyState === 4 && x.status === 200) {
                try {
                    var j = JSON.parse(x.responseText)
                    weatherStore.temp = Math.round(j.current.temperature_2m)
                    weatherStore.cond = root.weatherText(j.current.weather_code)
                    root.weatherGlyphText = root.weatherGlyph(j.current.weather_code)
                    weatherStore.at = Date.now()
                } catch (e) {
                }
            }
        }
        x.send()
    }

    Timer {
        interval: 1200
        running: true
        repeat: false
        onTriggered: root.loadWeather()
    }
    Timer {
        interval: 30 * 60 * 1000
        running: true
        repeat: true
        onTriggered: root.loadWeather()
    }

    function parseArgs() {
        var a = Qt.application.arguments || []
        for (var i = 0; i < a.length; i++) {
            var v = String(a[i])
            if (v === "light" || v === "dark") root.theme = v
            else if (v === "ar" || v === "en") root.lang = v
            else if (/\.json$/.test(v)) root.infoUrl = "file://" + v
        }
    }
    Component.onCompleted: parseArgs()

    // ================= الواجهة =================
    Item {
        anchors.fill: parent

        // الخلفية
        Image {
            anchors.fill: parent
            source: "file:///usr/share/wallpapers/hook-os/wallpaper.png"
            fillMode: Image.PreserveAspectCrop
            asynchronous: false
        }
        // طبقة الوضع الغامق
        Rectangle {
            anchors.fill: parent
            visible: root.dark
            color: "#0b3f3b"
            opacity: 0.80
        }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: -18
            spacing: 4

            // شارة ترحيب
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                width: welcomeRow.implicitWidth + 34
                height: 36
                radius: 18
                color: root.cardBg
                border.color: root.cardLine
                border.width: 1
                Row {
                    id: welcomeRow
                    anchors.centerIn: parent
                    spacing: 8
                    Rectangle {
                        width: 10
                        height: 10
                        radius: 5
                        color: root.orange
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: root.ar ? "أهلاً بيك في Hook OS" : "Welcome to Hook OS"
                        color: root.ink
                        font.family: root.fontFam
                        font.pixelSize: 15
                        font.weight: Font.DemiBold
                    }
                }
            }

            Item { width: 1; height: 6 }

            // الساعة الكبيرة
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.clockText
                color: root.ink
                font.family: root.fontFam
                font.pixelSize: Math.max(88, Math.min(168, Math.round(root.width * 0.115)))
                font.weight: Font.Black
                style: Text.Raised
                styleColor: root.dark ? Qt.rgba(0, 0, 0, 0.35) : Qt.rgba(0.996, 0.314, 0.176, 0.18)
            }

            // التاريخ الميلادي
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.dateLine()
                color: root.ink
                font.family: root.fontFam
                font.pixelSize: 26
                font.weight: Font.DemiBold
            }

            // التاريخ الهجري
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: text !== ""
                text: root.hijriLine()
                color: root.subInk
                font.family: root.fontFam
                font.pixelSize: 16
            }

            Item { width: 1; height: 22 }

            // كروت المعلومات
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 18
                layoutDirection: root.ar ? Qt.RightToLeft : Qt.LeftToRight

                // ---------- كارت الطقس ----------
                Rectangle {
                    width: 232
                    height: 158
                    radius: 24
                    color: root.cardBg
                    border.color: root.cardLine
                    border.width: 1

                    Column {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 2

                        Row {
                            spacing: 8
                            Text {
                                text: root.ar ? "الطقس" : "Weather"
                                color: root.subInk
                                font.family: root.fontFam
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                            }
                            Text {
                                text: "• " + (root.ar ? "القاهرة" : "Cairo")
                                color: root.orange
                                font.family: root.fontFam
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                            }
                        }

                        Item { width: 1; height: 6 }

                        Row {
                            spacing: 12
                            Text {
                                text: root.weatherGlyphText
                                color: root.orange
                                font.family: root.fontFam
                                font.pixelSize: 46
                                font.weight: Font.Bold
                            }
                            Column {
                                anchors.verticalCenter: parent.verticalCenter
                                Text {
                                    text: root.weatherOk ? (Math.round(weatherStore.temp) + "°") : "—"
                                    color: root.ink
                                    font.family: root.fontFam
                                    font.pixelSize: 42
                                    font.weight: Font.Black
                                }
                            }
                        }

                        Text {
                            visible: root.weatherOk && root.weatherCond !== ""
                            text: root.weatherCond
                            color: root.ink
                            font.family: root.fontFam
                            font.pixelSize: 17
                            font.weight: Font.DemiBold
                        }
                        Text {
                            visible: !root.weatherOk
                            text: root.ar ? "محتاج نت عشان نجيب الطقس" : "Connect to see the weather"
                            color: root.subInk
                            font.family: root.fontFam
                            font.pixelSize: 14
                        }
                    }
                }

                // ---------- كارت الجهاز ----------
                Rectangle {
                    width: 300
                    height: 158
                    radius: 24
                    color: root.cardBg
                    border.color: root.cardLine
                    border.width: 1

                    Column {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 8

                        Row {
                            spacing: 8
                            Text {
                                text: root.ar ? "حالة الجهاز" : "System"
                                color: root.subInk
                                font.family: root.fontFam
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                            }
                            Text {
                                visible: root.batt >= 0
                                text: root.batt + "% " + (root.charging ? "⚡" : (root.dark ? "🔋" : "🔋"))
                                color: root.orange
                                font.family: root.fontFam
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                            }
                        }

                        // المعالج
                        Row {
                            spacing: 10
                            Text {
                                text: root.ar ? "المعالج" : "CPU"
                                color: root.ink
                                font.family: root.fontFam
                                font.pixelSize: 14
                                width: 62
                            }
                            Rectangle {
                                width: 164
                                height: 8
                                radius: 4
                                color: root.trackBg
                                anchors.verticalCenter: parent.verticalCenter
                                Rectangle {
                                    width: parent.width * Math.max(0, Math.min(1, root.cpu / 100))
                                    height: parent.height
                                    radius: 4
                                    color: root.orange
                                }
                            }
                            Text {
                                text: root.cpu + "%"
                                color: root.ink
                                font.family: root.fontFam
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                            }
                        }

                        // الرام
                        Row {
                            spacing: 10
                            Text {
                                text: root.ar ? "الذاكرة" : "RAM"
                                color: root.ink
                                font.family: root.fontFam
                                font.pixelSize: 14
                                width: 62
                            }
                            Rectangle {
                                width: 164
                                height: 8
                                radius: 4
                                color: root.trackBg
                                anchors.verticalCenter: parent.verticalCenter
                                Rectangle {
                                    width: parent.width * Math.max(0, Math.min(1, root.mem / 100))
                                    height: parent.height
                                    radius: 4
                                    color: root.dark ? "#ffb199" : "#1d1d1b"
                                }
                            }
                            Text {
                                text: root.mem + "%"
                                color: root.ink
                                font.family: root.fontFam
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                            }
                        }

                        Text {
                            text: root.memUsed + " / " + root.memTotal + (root.ar ? " جيجا مستخدمة" : " GB used")
                            color: root.subInk
                            font.family: root.fontFam
                            font.pixelSize: 13
                        }
                    }
                }

                // ---------- كارت الشبكة ----------
                Rectangle {
                    width: 232
                    height: 158
                    radius: 24
                    color: root.cardBg
                    border.color: root.cardLine
                    border.width: 1

                    Column {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 4

                        Text {
                            text: root.ar ? "الشبكة" : "Network"
                            color: root.subInk
                            font.family: root.fontFam
                            font.pixelSize: 14
                            font.weight: Font.DemiBold
                        }

                        Item { width: 1; height: 4 }

                        Text {
                            text: root.wifi !== "" ? "󰤨" : "󰤭"
                            visible: false
                            font.family: root.fontFam
                        }
                        Text {
                            text: root.wifi !== "" ? "Wi-Fi" : (root.ar ? "غير متصل" : "Offline")
                            color: root.wifi !== "" ? root.orange : root.subInk
                            font.family: root.fontFam
                            font.pixelSize: 24
                            font.weight: Font.Black
                        }
                        Text {
                            visible: root.wifi !== ""
                            text: root.wifi
                            width: parent.width
                            elide: Text.ElideRight
                            color: root.ink
                            font.family: root.fontFam
                            font.pixelSize: 17
                            font.weight: Font.DemiBold
                        }
                        Text {
                            visible: root.ip !== ""
                            text: root.ip
                            color: root.subInk
                            font.family: root.fontFam
                            font.pixelSize: 13
                        }
                        Item { width: 1; height: 2 }
                        Text {
                            visible: root.vol >= 0
                            text: (root.ar ? "الصوت " : "Sound ") + (root.muted ? (root.ar ? "مكتوم" : "Muted") : (root.vol + "%"))
                            color: root.subInk
                            font.family: root.fontFam
                            font.pixelSize: 13
                        }
                    }
                }
            }
        }

        // توقيع صغير أسفل الشاشة
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 84
            text: "Hook OS  •  Catch The Attention"
            color: root.subInk
            opacity: 0.75
            font.family: root.fontFam
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }
    }
}
