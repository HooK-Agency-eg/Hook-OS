// Hook OS - Hook Settings (مركز الإعدادات)
// ألوان هوك (برتقالي #fe502d / كريمي #fffdef / حبر #1d1d1b / أخضر غامق #0a3f3b) + وضع غامق
// بيتحكم في: المظهر، الإضاءة، الصوت، الواي فاي والبلوتوث، اللغة، التاتش والكيبورد، الطاقة، النظام
// الأوامر بتتنفذ عن طريق روابط hook-action:// (بتتفتح بـ xdg-open)
import QtQuick
import QtQml
import QtQuick.Window
import QtQuick.Layouts
import QtQuick.Controls

Window {
    id: root
    visible: true
    width: 1080
    height: 720
    minimumWidth: 920
    minimumHeight: 620
    title: root.ar ? "إعدادات Hook" : "Hook Settings"
    color: root.bg

    // ---- باراميترات من hook-settings: light|dark ، ملف المعلومات ، ar|en ----
    property string theme: "light"
    property string lang: "ar"
    property string infoUrl: ""
    property bool dark: theme === "dark"
    property bool ar: lang !== "en"
    property string page: "appearance"
    property string query: ""

    readonly property color accent: "#fe502d"
    readonly property color bg: dark ? "#0a3f3b" : "#fffdef"
    readonly property color sidebarBg: dark ? "#082e2b" : "#f7efdd"
    readonly property color cardBg: dark ? "#0e4a45" : "#fffef7"
    readonly property color cardLine: dark ? "#1c5a54" : "#e7dcc6"
    readonly property color ink: dark ? "#fffdef" : "#1d1d1b"
    readonly property color subInk: dark ? "#b9d6cf" : "#6b6455"
    readonly property color trackBg: dark ? "#17524c" : "#e8dfcc"
    readonly property color inputBg: dark ? "#0b423d" : "#fffef7"

    function act(u) {
        Qt.openUrlExternally("hook-action://" + u)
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

    // ---- معلومات الجهاز ----
    property var sys: ({})
    property int cpu: sys.cpu !== undefined ? sys.cpu : 0
    property int mem: sys.mem !== undefined ? sys.mem : 0
    property string memUsed: sys.memused !== undefined ? String(sys.memused) : "—"
    property string memTotal: sys.memtotal !== undefined ? String(sys.memtotal) : "—"
    property int batt: sys.batt !== undefined ? sys.batt : -1
    property bool charging: sys.charging === 1 || sys.charging === true
    property string wifi: sys.wifi !== undefined ? String(sys.wifi) : ""
    property string ip: sys.ip !== undefined ? String(sys.ip) : ""
    property int bt: sys.bt !== undefined ? sys.bt : -1
    property int vol: sys.vol !== undefined ? sys.vol : -1
    property bool muted: sys.muted === 1 || sys.muted === true
    property int bright: sys.bright !== undefined ? sys.bright : -1
    property int tapOn: sys.tap !== undefined ? sys.tap : 1
    property int naturalOn: sys.natural !== undefined ? sys.natural : 0
    property int disk: sys.disk !== undefined ? sys.disk : 0
    property string hostName: sys.host !== undefined ? String(sys.host) : "hook-pc"
    property real lastVolTouch: 0
    property real lastBrightTouch: 0
    property bool sysLoaded: false

    function loadSys() {
        if (!infoUrl)
            return
        var x = new XMLHttpRequest()
        x.open("GET", infoUrl + "?t=" + Date.now() + "." + Math.floor(Math.random() * 100000), true)
        x.onreadystatechange = function () {
            if (x.readyState === 4 && x.status === 200) {
                try {
                    var j = JSON.parse(x.responseText)
                    root.sys = j
                    root.sysLoaded = true
                    root.syncControls()
                } catch (e) {
                }
            }
        }
        x.send()
    }

    function syncControls() {
        var now = Date.now()
        if (!volSave.running && !volSlider.pressed && (now - lastVolTouch > 2200) && root.vol >= 0)
            volSlider.value = root.vol
        if (!brightSave.running && !brightSlider.pressed && (now - lastBrightTouch > 2200) && root.bright >= 0) {
            var b = Math.max(brightSlider.from, Math.min(brightSlider.to, root.bright))
            brightSlider.value = b
        }
    }

    Timer {
        interval: 1000
        running: root.infoUrl !== ""
        repeat: true
        triggeredOnStart: true
        onTriggered: root.loadSys()
    }

    // ---- الأقسام ----
    property var cats: [
        { id: "appearance", ar: "المظهر والثيمات", en: "Appearance", sar: "الوضع الفاتح والغامق وألوان Hook", sen: "Light, dark and Hook colours" },
        { id: "display", ar: "الشاشة والإضاءة", en: "Display & brightness", sar: "شدة إضاءة الشاشة والدقة", sen: "Screen brightness and resolution" },
        { id: "sound", ar: "الصوت", en: "Sound", sar: "مستوى الصوت والكتم والمكبر", sen: "Volume, mute and speakers" },
        { id: "network", ar: "الشبكة والبلوتوث", en: "Network & Bluetooth", sar: "الواي فاي والبلوتوث والأجهزة", sen: "Wi-Fi, Bluetooth and devices" },
        { id: "language", ar: "اللغة والمنطقة", en: "Language & region", sar: "عربي / English", sen: "Arabic / English" },
        { id: "touch", ar: "التاتش والكيبورد", en: "Touch & keyboard", sar: "التاتش باد والتاتش سكرين والكيبورد", sen: "Touchpad, touchscreen and keyboard" },
        { id: "power", ar: "الطاقة والقفل", en: "Power & lock", sar: "البطارية والقفل التلقائي", sen: "Battery and auto-lock" },
        { id: "system", ar: "النظام والتحديث", en: "System & update", sar: "التحديث والنسخ الاحتياطي وحول النظام", sen: "Updates, backup and about" }
    ]
    property int catIndex: 0
    property var cur: cats[catIndex]
    // أي تغيير في القسم من القائمة الجانبية أو البحث بيغيّر الصفحة المعروضة
    onCatIndexChanged: {
        if (catIndex >= 0 && catIndex < cats.length) {
            root.page = cats[catIndex].id
            flick.contentY = 0
        }
    }

    function matchCat(c, q) {
        if (q === "")
            return true
        var s = (c.ar + " " + c.en + " " + c.sar + " " + c.sen).toLowerCase()
        return s.indexOf(q.toLowerCase()) >= 0
    }

    Connections {
        target: searchInput
        function onTextChanged() {
            root.query = searchInput.text
            var q = searchInput.text
            for (var i = 0; i < root.cats.length; i++) {
                if (root.matchCat(root.cats[i], q)) {
                    if (root.catIndex !== i)
                        root.catIndex = i
                    else
                        root.page = root.cats[i].id
                    break
                }
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ================== الشريط الجانبي ==================
        Rectangle {
            Layout.preferredWidth: 268
            Layout.fillHeight: true
            color: root.sidebarBg

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 18
                spacing: 12

                // الشعار
                RowLayout {
                    spacing: 12
                    Rectangle {
                        width: 44
                        height: 44
                        radius: 13
                        color: root.accent
                        Text {
                            anchors.centerIn: parent
                            text: "H"
                            color: "#fffdef"
                            font.family: "Noto Sans Arabic"
                            font.pixelSize: 26
                            font.weight: Font.Black
                        }
                    }
                    ColumnLayout {
                        spacing: 0
                        Text {
                            text: "Hook"
                            color: root.ink
                            font.family: "Noto Sans Arabic"
                            font.pixelSize: 23
                            font.weight: Font.Black
                        }
                        Text {
                            text: root.ar ? "الإعدادات" : "Settings"
                            color: root.subInk
                            font.family: "Noto Sans Arabic"
                            font.pixelSize: 13
                        }
                    }
                    Item { Layout.fillWidth: true }
                }

                // البحث
                TextField {
                    id: searchInput
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    placeholderText: root.ar ? "ابحث في الإعدادات..." : "Search settings..."
                    placeholderTextColor: root.subInk
                    color: root.ink
                    font.family: "Noto Sans Arabic"
                    font.pixelSize: 14
                    leftPadding: 14
                    rightPadding: 14
                    selectByMouse: true
                    background: Rectangle {
                        color: root.inputBg
                        radius: 12
                        border.color: searchInput.activeFocus ? root.accent : root.cardLine
                        border.width: searchInput.activeFocus ? 2 : 1
                    }
                }

                // قائمة الأقسام
                Flickable {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentHeight: catCol.implicitHeight
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds

                    Column {
                        id: catCol
                        width: parent.width
                        spacing: 6

                        Repeater {
                            model: root.cats
                            delegate: Rectangle {
                                id: catItem
                                width: catCol.width
                                height: 48
                                radius: 12
                                visible: root.matchCat(modelData, root.query)
                                color: root.catIndex === index ? root.accent : (catMa.containsMouse ? Qt.rgba(0.996, 0.314, 0.176, 0.13) : "transparent")

                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.leftMargin: 16
                                    anchors.right: parent.right
                                    anchors.rightMargin: 10
                                    text: root.ar ? modelData.ar : modelData.en
                                    elide: Text.ElideRight
                                    color: root.catIndex === index ? "#fffdef" : root.ink
                                    font.family: "Noto Sans Arabic"
                                    font.pixelSize: 15
                                    font.weight: root.catIndex === index ? Font.Bold : Font.DemiBold
                                }
                                MouseArea {
                                    id: catMa
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root.catIndex = index
                                }
                            }
                        }
                    }
                }

                // أزرار سريعة تحت
                RowLayout {
                    spacing: 8
                    HButton {
                        Layout.fillWidth: true
                        text: root.ar ? "قفل الشاشة" : "Lock"
                        fontSize: 13
                        accent: root.accent
                        textColor: root.ink
                        fillCol: root.cardBg
                        borderCol: root.cardLine
                        onClicked: root.act("lock")
                    }
                    HButton {
                        Layout.fillWidth: true
                        text: root.ar ? "تسجيل الخروج" : "Log out"
                        fontSize: 13
                        accent: root.accent
                        textColor: root.ink
                        fillCol: root.cardBg
                        borderCol: root.cardLine
                        onClicked: root.act("logout")
                    }
                }
            }
        }

        // ================== المحتوى ==================
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: root.bg

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // الهيدر
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 30
                    Layout.rightMargin: 30
                    Layout.topMargin: 24
                    Layout.bottomMargin: 6
                    spacing: 14

                    ColumnLayout {
                        spacing: 2
                        Text {
                            text: root.ar ? root.cur.ar : root.cur.en
                            color: root.ink
                            font.family: "Noto Sans Arabic"
                            font.pixelSize: 28
                            font.weight: Font.Black
                        }
                        Text {
                            text: root.ar ? root.cur.sar : root.cur.sen
                            color: root.subInk
                            font.family: "Noto Sans Arabic"
                            font.pixelSize: 14
                        }
                    }
                    Item { Layout.fillWidth: true }

                    RowLayout {
                        spacing: 8
                        HButton {
                            text: root.ar ? "فاتح" : "Light"
                            active: !root.dark
                            fontSize: 13
                            accent: root.accent
                            textColor: root.ink
                            fillCol: root.cardBg
                            borderCol: root.cardLine
                            onClicked: { root.theme = "light"; root.act("theme/light") }
                        }
                        HButton {
                            text: root.ar ? "غامق" : "Dark"
                            active: root.dark
                            fontSize: 13
                            accent: root.accent
                            textColor: root.ink
                            fillCol: root.cardBg
                            borderCol: root.cardLine
                            onClicked: { root.theme = "dark"; root.act("theme/dark") }
                        }
                    }
                }

                Flickable {
                    id: flick
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    contentWidth: width
                    contentHeight: pageCol.implicitHeight + 60
                    boundsBehavior: Flickable.StopAtBounds

                    ColumnLayout {
                        id: pageCol
                        x: 30
                        y: 10
                        width: flick.width - 60
                        spacing: 16

                        // ========== المظهر ==========
                        ColumnLayout {
                            visible: root.page === "appearance"
                            Layout.fillWidth: true
                            spacing: 16

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "وضع النظام" : "System mode"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                HText { sub: true; text: root.ar ? "الوضع الفاتح هو الأساس (كريمي + برتقالي)، والغامق بيحوّل كل البرامج والأشرطة لدرجات الأخضر الغامق مع نفس البرتقالي." : "Light is the default (cream + orange). Dark switches every app and panel to deep teal with the same orange."; textColor: root.ink; subColor: root.subInk }

                                RowLayout {
                                    spacing: 14
                                    // معاينة الفاتح
                                    Rectangle {
                                        width: 250
                                        height: 132
                                        radius: 16
                                        color: "#fffdef"
                                        border.color: !root.dark ? root.accent : "#e7dcc6"
                                        border.width: !root.dark ? 3 : 1
                                        Rectangle { x: 14; y: 14; width: 74; height: 12; radius: 6; color: "#fe502d" }
                                        Rectangle { x: 14; y: 38; width: 190; height: 18; radius: 6; color: "#1d1d1b" }
                                        Rectangle { x: 14; y: 64; width: 140; height: 10; radius: 5; color: "#6b6455"; opacity: 0.55 }
                                        Rectangle { x: 14; y: 90; width: 78; height: 26; radius: 13; color: "#fe502d" }
                                        Rectangle { x: 102; y: 90; width: 78; height: 26; radius: 13; color: "#1d1d1b" }
                                        Text { x: 14; y: 104; text: root.ar ? "فاتح" : "Light"; color: "#fffdef"; font.family: "Noto Sans Arabic"; font.pixelSize: 11; font.weight: Font.Bold }
                                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: { root.theme = "light"; root.act("theme/light") } }
                                    }
                                    // معاينة الغامق
                                    Rectangle {
                                        width: 250
                                        height: 132
                                        radius: 16
                                        color: "#0a3f3b"
                                        border.color: root.dark ? root.accent : "#1c5a54"
                                        border.width: root.dark ? 3 : 1
                                        Rectangle { x: 14; y: 14; width: 74; height: 12; radius: 6; color: "#fe502d" }
                                        Rectangle { x: 14; y: 38; width: 190; height: 18; radius: 6; color: "#fffdef" }
                                        Rectangle { x: 14; y: 64; width: 140; height: 10; radius: 5; color: "#b9d6cf"; opacity: 0.6 }
                                        Rectangle { x: 14; y: 90; width: 78; height: 26; radius: 13; color: "#fe502d" }
                                        Rectangle { x: 102; y: 90; width: 78; height: 26; radius: 13; color: "#fffdef" }
                                        Text { x: 120; y: 104; text: root.ar ? "غامق" : "Dark"; color: "#1d1d1b"; font.family: "Noto Sans Arabic"; font.pixelSize: 11; font.weight: Font.Bold }
                                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: { root.theme = "dark"; root.act("theme/dark") } }
                                    }
                                }
                            }

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "ألوان Hook" : "Hook colours"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                RowLayout {
                                    spacing: 12
                                    Repeater {
                                        model: [
                                            { c: "#fe502d", n: root.ar ? "برتقالي Hook" : "Hook orange" },
                                            { c: "#ff512d", n: root.ar ? "برتقالي فاتح" : "Bright orange" },
                                            { c: "#fffdef", n: root.ar ? "كريمي" : "Cream" },
                                            { c: "#1d1d1b", n: root.ar ? "حبر" : "Ink" },
                                            { c: "#0a3f3b", n: root.ar ? "أخضر غامق" : "Deep teal" }
                                        ]
                                        delegate: ColumnLayout {
                                            spacing: 6
                                            Rectangle { width: 92; height: 56; radius: 14; color: modelData.c; border.color: root.cardLine; border.width: 1 }
                                            Text { text: modelData.n; color: root.subInk; font.family: "Noto Sans Arabic"; font.pixelSize: 12 }
                                        }
                                    }
                                }
                            }

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "ثيم البرامج" : "Application theme"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                HText { sub: true; text: root.ar ? "الوضع الفاتح والغامق بيغيّروا كمان ألوان البرامج (GTK) وإطار النوافذ والمتصفح. لو عايز تغيّر حاجات تانية زي الخط أو تأثيرات النوافذ:" : "Light and dark also restyle apps (GTK), window borders and the browser. For fonts and window effects:"; textColor: root.ink; subColor: root.subInk }
                                RowLayout {
                                    HButton { text: root.ar ? "إعدادات المظهر المتقدمة" : "Advanced appearance"; primary: true; accent: root.accent; onClicked: root.act("appearance") }
                                }
                            }
                        }

                        // ========== الشاشة والإضاءة ==========
                        ColumnLayout {
                            visible: root.page === "display"
                            Layout.fillWidth: true
                            spacing: 16

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "إضاءة الشاشة" : "Screen brightness"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }

                                RowLayout {
                                    spacing: 14
                                    HSlider {
                                        id: brightSlider
                                        from: 10
                                        to: 100
                                        value: root.bright >= 0 ? Math.max(10, Math.min(100, root.bright)) : 80
                                        enabled: root.bright >= 0
                                        accent: root.accent
                                        trackCol: root.trackBg
                                        onMoved: {
                                            root.lastBrightTouch = Date.now()
                                            root.bright = Math.round(value)
                                            brightSave.restart()
                                        }
                                    }
                                    Text {
                                        text: Math.round(brightSlider.value) + "%"
                                        color: root.ink
                                        font.family: "Noto Sans Arabic"
                                        font.pixelSize: 20
                                        font.weight: Font.Black
                                        Layout.preferredWidth: 64
                                    }
                                }
                                HText {
                                    sub: true
                                    visible: root.bright < 0
                                    text: root.ar ? "الجهاز ده مش بيدعم التحكم في الإضاءة من النظام (شاشة خارجية أو جهاز افتراضي)." : "This device does not expose a backlight control (external monitor or virtual machine)."
                                    textColor: root.ink
                                    subColor: root.subInk
                                }
                                HText {
                                    sub: true
                                    text: root.ar ? "اسحب الشريط أو استخدم اختصارات الكيبورد: Fn مع مفاتيح الإضاءة أو F6/F7 مع Shift و Ctrl." : "Drag the slider, or use Fn brightness keys or Shift+Ctrl+F6/F7."
                                    textColor: root.ink
                                    subColor: root.subInk
                                }
                                RowLayout {
                                    spacing: 10
                                    HButton { text: root.ar ? "أقصى إضاءة" : "Max"; accent: root.accent; textColor: root.ink; fillCol: root.inputBg; borderCol: root.cardLine; onClicked: { brightSlider.value = 100; root.lastBrightTouch = Date.now(); root.bright = 100; brightSave.restart() } }
                                    HButton { text: root.ar ? "إضاءة هادية" : "Dim"; accent: root.accent; textColor: root.ink; fillCol: root.inputBg; borderCol: root.cardLine; onClicked: { brightSlider.value = 35; root.lastBrightTouch = Date.now(); root.bright = 35; brightSave.restart() } }
                                }
                            }

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "الدقة وتعدد الشاشات" : "Resolution & multiple displays"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                HText { sub: true; text: root.ar ? "غيّر دقة الشاشة، ترتيب الشاشات، أو الدوران من إعدادات الشاشة." : "Change resolution, display arrangement or rotation in display settings."; textColor: root.ink; subColor: root.subInk }
                                RowLayout {
                                    HButton { text: root.ar ? "إعدادات الشاشة" : "Display settings"; primary: true; accent: root.accent; onClicked: root.act("display") }
                                }
                            }
                        }

                        // ========== الصوت ==========
                        ColumnLayout {
                            visible: root.page === "sound"
                            Layout.fillWidth: true
                            spacing: 16

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "مستوى الصوت" : "Volume"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }

                                RowLayout {
                                    spacing: 14
                                    HSlider {
                                        id: volSlider
                                        value: root.vol >= 0 ? Math.max(0, Math.min(100, root.vol)) : 50
                                        enabled: root.vol >= 0
                                        accent: root.accent
                                        trackCol: root.trackBg
                                        onMoved: {
                                            root.lastVolTouch = Date.now()
                                            root.muted = false
                                            volSave.restart()
                                        }
                                    }
                                    Text {
                                        text: !root.ar ? (Math.round(volSlider.value) + "%") : (Math.round(volSlider.value) + "%")
                                        color: root.ink
                                        font.family: "Noto Sans Arabic"
                                        font.pixelSize: 20
                                        font.weight: Font.Black
                                        Layout.preferredWidth: 64
                                    }
                                }
                                HText {
                                    sub: true
                                    visible: root.vol < 0
                                    text: root.ar ? "خدمة الصوت لسه بتشتغل... جرّب بعد ثانية، أو افتح أدوات الصوت." : "Sound service is still starting, or open the mixer."
                                    textColor: root.ink
                                    subColor: root.subInk
                                }
                                RowLayout {
                                    spacing: 10
                                    HButton {
                                        text: root.muted ? (root.ar ? "إلغاء الكتم" : "Unmute") : (root.ar ? "كتم الصوت" : "Mute")
                                        active: root.muted
                                        accent: root.accent
                                        textColor: root.ink
                                        fillCol: root.inputBg
                                        borderCol: root.cardLine
                                        onClicked: { root.lastVolTouch = Date.now(); root.act("mute") }
                                    }
                                    HButton { text: root.ar ? "أدوات الصوت المتقدمة" : "Advanced mixer"; primary: true; accent: root.accent; onClicked: root.act("sound") }
                                }
                            }

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "معلومات" : "Info"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                HText { sub: true; text: root.ar ? "الصوت شغال بـ PipeWire. من أدوات الصوت تقدر تحدد سماعات أو مايك أو بلوتوث وتظبط صوت كل برنامج لوحده." : "Audio runs on PipeWire. The mixer lets you pick speakers, mic or Bluetooth and set per-app volume."; textColor: root.ink; subColor: root.subInk }
                            }
                        }

                        // ========== الشبكة والبلوتوث ==========
                        ColumnLayout {
                            visible: root.page === "network"
                            Layout.fillWidth: true
                            spacing: 16

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "الواي فاي" : "Wi-Fi"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                RowLayout {
                                    spacing: 10
                                    Rectangle { width: 12; height: 12; radius: 6; color: root.wifi !== "" ? "#2e9e5b" : root.subInk; Layout.alignment: Qt.AlignVCenter }
                                    HText {
                                        text: root.wifi !== "" ? (root.ar ? "متصل بـ " : "Connected to ") + root.wifi : (root.ar ? "غير متصل بأي شبكة" : "Not connected")
                                        textColor: root.ink
                                        subColor: root.subInk
                                        font.pixelSize: 17
                                    }
                                }
                                HText { visible: root.ip !== ""; sub: true; text: root.ar ? "عنوان الجهاز: " : "IP address: " ; textColor: root.ink; subColor: root.subInk }
                                Text { visible: root.ip !== ""; text: "IP  " + root.ip; color: root.ink; font.family: "Noto Sans Arabic"; font.pixelSize: 15; font.weight: Font.DemiBold; Layout.leftMargin: 22 }
                                HText { sub: true; text: root.ar ? "علشان تختار شبكة جديدة: اضغط على أيقونة الواي فاي في الشريط تحت، أو افتح مدير الاتصالات من الزرار." : "To pick a new network click the Wi-Fi icon in the panel, or use the button."; textColor: root.ink; subColor: root.subInk }
                                RowLayout {
                                    HButton { text: root.ar ? "إعدادات الواي فاي" : "Wi-Fi settings"; primary: true; accent: root.accent; onClicked: root.act("wifi") }
                                }
                            }

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "البلوتوث" : "Bluetooth"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                HText {
                                    sub: true
                                    text: root.bt === 1 ? (root.ar ? "البلوتوث شغال — تقدر تقترن بالسماعات أو الماوس أو الموبايل." : "Bluetooth is on - ready to pair headphones, mouse or phone.")
                                        : (root.bt === 0 ? (root.ar ? "البلوتوث مقفول." : "Bluetooth is off.")
                                        : (root.ar ? "حالة البلوتوث مش معروفة (الخدمة لسه بتشتغل)." : "Bluetooth status unknown (service is starting)."))
                                    textColor: root.ink
                                    subColor: root.subInk
                                }
                                RowLayout {
                                    spacing: 10
                                    HButton { text: root.ar ? "تشغيل البلوتوث" : "Turn on"; active: root.bt === 1; accent: root.accent; textColor: root.ink; fillCol: root.inputBg; borderCol: root.cardLine; onClicked: root.act("bluetooth/on") }
                                    HButton { text: root.ar ? "إيقاف البلوتوث" : "Turn off"; active: root.bt === 0; accent: root.accent; textColor: root.ink; fillCol: root.inputBg; borderCol: root.cardLine; onClicked: root.act("bluetooth/off") }
                                    HButton { text: root.ar ? "الأجهزة والاقتران" : "Devices & pairing"; primary: true; accent: root.accent; onClicked: root.act("bluetooth") }
                                }
                            }
                        }

                        // ========== اللغة ==========
                        ColumnLayout {
                            visible: root.page === "language"
                            Layout.fillWidth: true
                            spacing: 16

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "لغة النظام" : "System language"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                HText { sub: true; text: root.ar ? "اختار اللغة اللي تناسبك. اللغة بتتغير في كل البرامج والقوائم." : "Pick your language. It changes across every app and menu."; textColor: root.ink; subColor: root.subInk }

                                RowLayout {
                                    spacing: 12
                                    // عربي
                                    Rectangle {
                                        width: 260
                                        height: 96
                                        radius: 16
                                        color: root.cardBg
                                        border.color: root.ar ? root.accent : root.cardLine
                                        border.width: root.ar ? 3 : 1
                                        ColumnLayout { anchors.fill: parent; anchors.margins: 14; spacing: 2
                                            Text { text: "العربية"; color: root.ink; font.family: "Noto Sans Arabic"; font.pixelSize: 20; font.weight: Font.Black }
                                            Text { text: "مصر · من الشمال للّيمين"; color: root.subInk; font.family: "Noto Sans Arabic"; font.pixelSize: 13 }
                                        }
                                        Text { visible: root.ar; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 12; text: "✓"; color: root.accent; font.pixelSize: 22; font.weight: Font.Black }
                                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: { root.lang = "ar"; root.act("lang/ar") } }
                                    }
                                    // English
                                    Rectangle {
                                        width: 260
                                        height: 96
                                        radius: 16
                                        color: root.cardBg
                                        border.color: !root.ar ? root.accent : root.cardLine
                                        border.width: !root.ar ? 3 : 1
                                        ColumnLayout { anchors.fill: parent; anchors.margins: 14; spacing: 2
                                            Text { text: "English"; color: root.ink; font.family: "Noto Sans Arabic"; font.pixelSize: 20; font.weight: Font.Black }
                                            Text { text: "Egypt · Left to right"; color: root.subInk; font.family: "Noto Sans Arabic"; font.pixelSize: 13 }
                                        }
                                        Text { visible: !root.ar; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 12; text: "✓"; color: root.accent; font.pixelSize: 22; font.weight: Font.Black }
                                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: { root.lang = "en"; root.act("lang/en") } }
                                    }
                                }
                                HText { sub: true; text: root.ar ? "ملحوظة: بعد التغيير سجّل خروج وادخل تاني عشان كل البرامج (المتصفح، البرامج، شاشة الدخول) تظهر باللغة الجديدة." : "Note: log out and back in so every app (browser, apps, login screen) shows the new language."; textColor: root.ink; subColor: root.subInk }
                                RowLayout {
                                    HButton { text: root.ar ? "تسجيل الخروج الآن" : "Log out now"; primary: true; accent: root.accent; onClicked: root.act("logout") }
                                }
                            }
                        }

                        // ========== التاتش والكيبورد ==========
                        ColumnLayout {
                            visible: root.page === "touch"
                            Layout.fillWidth: true
                            spacing: 16

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "التاتش باد (اللمس على اللابتوب)" : "Touchpad"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                HText { sub: true; text: root.ar ? "النقر باللمس: اضغط ضغطة خفيفة بإصبع واحد = كليك. الضغط المطوّل = كليك يمين." : "Tap to click: a light one-finger tap = click. Long press = right click."; textColor: root.ink; subColor: root.subInk }
                                RowLayout {
                                    spacing: 10
                                    HButton { text: root.ar ? "النقر باللمس: تشغيل" : "Tap to click: On"; active: root.tapOn === 1; accent: root.accent; textColor: root.ink; fillCol: root.inputBg; borderCol: root.cardLine; onClicked: root.act("touch/tap/on") }
                                    HButton { text: root.ar ? "إيقاف" : "Off"; active: root.tapOn === 0; accent: root.accent; textColor: root.ink; fillCol: root.inputBg; borderCol: root.cardLine; onClicked: root.act("touch/tap/off") }
                                }
                                HText { sub: true; text: root.ar ? "التمرير الطبيعي (زي الموبايل: حرّك صوابعك لفوق فينزل المحتوى)" : "Natural scrolling (like a phone: swipe up and content moves up)"; textColor: root.ink; subColor: root.subInk }
                                RowLayout {
                                    spacing: 10
                                    HButton { text: root.ar ? "طبيعي: تشغيل" : "Natural: On"; active: root.naturalOn === 1; accent: root.accent; textColor: root.ink; fillCol: root.inputBg; borderCol: root.cardLine; onClicked: root.act("touch/natural/on") }
                                    HButton { text: root.ar ? "إيقاف" : "Off"; active: root.naturalOn === 0; accent: root.accent; textColor: root.ink; fillCol: root.inputBg; borderCol: root.cardLine; onClicked: root.act("touch/natural/off") }
                                }
                                HText { sub: true; text: root.ar ? "ملحوظة: إعدادات التاتش بتتطبق بعد تسجيل الخروج والدخول تاني." : "Note: touchpad changes apply after logging out and back in."; textColor: root.ink; subColor: root.subInk }
                            }

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "شاشة اللمس (تابلت / لابتوب تاتش)" : "Touchscreen"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                HText { sub: true; text: root.ar ? "• الضغط بالإصبع = كليك في المكان اللي بتلمسه.\n• السحب بالإصبع = تمرير القوائم والصفحات (زي الموبايل).\n• الضغط المطوّل (اضغط وثبّت ثانية) = قائمة الخيارات / كليك يمين في المتصفح.\n• ضغطتين سريعة = زوم في المتصفح والصور." : "• Tap = click where you touch.\n• Drag = scroll lists and pages.\n• Long press = context menu / right click in the browser.\n• Double tap = zoom in browser and images."; textColor: root.ink; subColor: root.subInk }
                                RowLayout {
                                    spacing: 10
                                    HButton { text: root.ar ? "إظهار الكيبورد على الشاشة" : "Show on-screen keyboard"; primary: true; accent: root.accent; onClicked: root.act("keyboard") }
                                    HButton { text: root.ar ? "إخفاء الكيبورد" : "Hide keyboard"; accent: root.accent; textColor: root.ink; fillCol: root.inputBg; borderCol: root.cardLine; onClicked: root.act("keyboard/hide") }
                                }
                                HText { sub: true; text: root.ar ? "الكيبورد بيظهر تلقائيًا على الأجهزة اللي فيها شاشة تاتش، وممكن تظهره في أي وقت من هنا (مفيد للكتابة على التابلت)." : "The keyboard appears automatically on touchscreen devices, and you can open it any time from here."; textColor: root.ink; subColor: root.subInk }
                            }

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "الماوس والكيبورد" : "Mouse & keyboard"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                HText { sub: true; text: root.ar ? "سرعة الماوس، حجم المؤشر، لغة الكيبورد (عربي/إنجليزي بـ Alt+Shift) وإعداداتها المتقدمة." : "Pointer speed, cursor size, keyboard layout (Arabic/English with Alt+Shift) and more."; textColor: root.ink; subColor: root.subInk }
                                RowLayout {
                                    HButton { text: root.ar ? "إعدادات الماوس والكيبورد" : "Mouse & keyboard settings"; primary: true; accent: root.accent; onClicked: root.act("input") }
                                }
                            }
                        }

                        // ========== الطاقة والقفل ==========
                        ColumnLayout {
                            visible: root.page === "power"
                            Layout.fillWidth: true
                            spacing: 16

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "البطارية" : "Battery"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                Text {
                                    text: root.batt >= 0 ? (root.batt + "%  " + (root.charging ? (root.ar ? "⚡ بيشحن" : "⚡ Charging") : (root.ar ? "🔋 بالبطارية" : "🔋 On battery"))) : (root.ar ? "مفيش بطارية (جهاز مكتبي)" : "No battery (desktop)")
                                    color: root.ink
                                    font.family: "Noto Sans Arabic"
                                    font.pixelSize: 20
                                    font.weight: Font.DemiBold
                                }
                                Rectangle {
                                    visible: root.batt >= 0
                                    Layout.preferredWidth: 420
                                    Layout.preferredHeight: 12
                                    radius: 6
                                    color: root.trackBg
                                    Rectangle {
                                        width: parent.width * Math.max(0, Math.min(1, root.batt / 100))
                                        height: parent.height
                                        radius: 6
                                        color: root.batt <= 20 ? "#d8381a" : root.accent
                                    }
                                }
                            }

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "قفل الشاشة" : "Lock screen"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                HText { sub: true; text: root.ar ? "الشاشة بتتقفل تلقائيًا بعد 10 دقايق خمول، وممكن تقفلها فورًا من هنا أو بـ Ctrl+Alt+L." : "The screen locks after 10 minutes idle. Lock it now from here or with Ctrl+Alt+L."; textColor: root.ink; subColor: root.subInk }
                                RowLayout {
                                    spacing: 10
                                    HButton { text: root.ar ? "اقفل الشاشة الآن" : "Lock now"; primary: true; accent: root.accent; onClicked: root.act("lock") }
                                    HButton { text: root.ar ? "إعدادات الطاقة" : "Power settings"; accent: root.accent; textColor: root.ink; fillCol: root.inputBg; borderCol: root.cardLine; onClicked: root.act("power") }
                                }
                            }

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "حالة الجهاز" : "System status"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                HText { sub: true; text: (root.ar ? "المعالج: " : "CPU: ") + root.cpu + "%   ·   " + (root.ar ? "الذاكرة: " : "RAM: ") + root.mem + "% (" + root.memUsed + " / " + root.memTotal + (root.ar ? " جيجا)" : " GB)") + "   ·   " + (root.ar ? "المساحة: " : "Disk: ") + root.disk + "%"; textColor: root.ink; subColor: root.subInk }
                            }
                        }

                        // ========== النظام والتحديث ==========
                        ColumnLayout {
                            visible: root.page === "system"
                            Layout.fillWidth: true
                            spacing: 16

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "تحديث Hook OS" : "Hook OS update"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                HText { sub: true; text: root.ar ? "بيفحص التحديثات وينزّلها بضغطة واحدة من غير تيرمينال، وبياخد نسخة احتياطية قبل التحديث تلقائيًا." : "Checks and installs updates in one click, no terminal, with an automatic snapshot first."; textColor: root.ink; subColor: root.subInk }
                                RowLayout {
                                    HButton { text: root.ar ? "تحديث النظام الآن" : "Update now"; primary: true; accent: root.accent; onClicked: root.act("update") }
                                }
                            }

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "النسخ الاحتياطي" : "Backup"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                HText { sub: root.ar; text: root.ar ? "نسخة يومية تلقائية لملفاتك وإعداداتك (بتحتفظ بآخر 3 نسخ) + نسخة سريعة قبل أي تحديث. تقدر تاخد نسخة دلوقتي." : "Automatic daily backup of your files and settings (keeps the last 3) plus a quick snapshot before every update."; textColor: root.ink; subColor: root.subInk }
                                RowLayout {
                                    HButton { text: root.ar ? "خُد نسخة احتياطية دلوقتي" : "Back up now"; primary: true; accent: root.accent; onClicked: root.act("backup") }
                                }
                            }

                            HCard {
                                cardColor: root.cardBg
                                lineColor: root.cardLine
                                HText { text: root.ar ? "حول Hook OS" : "About Hook OS"; textColor: root.ink; subColor: root.subInk; font.pixelSize: 18; font.weight: Font.Bold }
                                RowLayout {
                                    spacing: 14
                                    Rectangle {
                                        width: 64; height: 64; radius: 18; color: root.accent
                                        Text { anchors.centerIn: parent; text: "H"; color: "#fffdef"; font.family: "Noto Sans Arabic"; font.pixelSize: 38; font.weight: Font.Black }
                                    }
                                    ColumnLayout {
                                        spacing: 2
                                        Text { text: "Hook OS 1.0"; color: root.ink; font.family: "Noto Sans Arabic"; font.pixelSize: 22; font.weight: Font.Black }
                                        Text { text: root.ar ? "نظام خفيف لـ Hook — سريع، عربي، ومن غير تعقيد." : "A lightweight system for Hook - fast, Arabic-first, simple."; color: root.subInk; font.family: "Noto Sans Arabic"; font.pixelSize: 14 }
                                    }
                                }
                                HText { sub: true; text: (root.ar ? "اسم الجهاز: " : "Device: ") + root.hostName + "   ·   " + (root.ar ? "المعالج: " : "CPU: ") + root.cpu + "%   ·   " + (root.ar ? "الذاكرة: " : "RAM: ") + root.mem + "%"; textColor: root.ink; subColor: root.subInk }
                                RowLayout {
                                    spacing: 10
                                    HButton { text: root.ar ? "فتح المتجر" : "Open store"; primary: true; accent: root.accent; onClicked: root.act("browser") }
                                    HButton { text: root.ar ? "إدارة المتجر (Hook Admin)" : "Hook Admin"; accent: root.accent; textColor: root.ink; fillCol: root.inputBg; borderCol: root.cardLine; onClicked: root.act("admin") }
                                    HButton { text: root.ar ? "تغيير كلمة السر" : "Change password"; accent: root.accent; textColor: root.ink; fillCol: root.inputBg; borderCol: root.cardLine; onClicked: root.act("password") }
                                }
                            }
                        }

                        Item { Layout.preferredHeight: 10 }
                    }

                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                }
            }
        }
    }

    // حفظ الصوت والإضاءة بعد ما المستخدم يبطّل سحب (تجميع الأوامر)
    Timer {
        id: volSave
        interval: 160
        repeat: false
        onTriggered: root.act("volume/" + Math.round(volSlider.value))
    }
    Timer {
        id: brightSave
        interval: 160
        repeat: false
        onTriggered: root.act("brightness/" + Math.round(brightSlider.value))
    }
}
