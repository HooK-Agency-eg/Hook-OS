# Hook OS — نسخة لينكس خاصة بهوك

دبيان 13 (trixie) مقصوص للحد الأدنى + LXQt + هوية هوك + نظام إدارة الموقع جواه.
الموقع نفسه بيفضل زي ما هو على GitHub Pages؛ النظام ده بيقلع على اللابتوب وبيفتح لوحة التحكم والبرنامج.

## الهدف الرقمي
| البند | الهدف |
|---|---|
| رام بعد الإقلاع | ٤٠٠–٤٥٠ ميجا (زاد شوية بعد إضافة الصوت والطباعة والإشعارات) |
| حجم الأيزو | أقل من ٩٠٠ ميجا |
| بعد التثبيت | ٢.٥–٣.٥ جيجا |
| عدد الباكدجات | حوالي ٦٠٠–٦٥٠ (أول بناء ناجح: ٧٠٩ باكدج) |

الأرقام دي أهداف بتتقاس فعليًا في كل بناء: الوركفلو بيقلّع الأيزو في QEMU وبياخد تقرير الإقلاع من السيريال (النواة، عدد الباكدجات، والرام) وبيحطه في `report.md`.

## الملفات
```
.github/workflows/build-iso.yml   بناء الأيزو + اختباره + نشره
live-build/auto/config            إعدادات البناء (دبيان ١٣، باكدجات، لغة، إقلاع)
live-build/config/package-lists/  الباكدجات اللي بتتحط
live-build/config/hooks/          الهوية، إعدادات النظام، التصفية
live-build/config/includes.chroot/  ملفات النظام (خلفيات، شاشة دخول، سكربتات)
live-build/config/includes.installer/preseed.cfg  إعدادات التثبيت التلقائي (بتدخل في initrd)
live-build/config/includes.binary/preseed.cfg     نسخة من نفس الملف على جذر الأيزو
live-build/config/bootloaders/grub-pc/grub.cfg    قائمة الإقلاع
branding/                         اللوجو والأصول
app/                              مكان برنامج الإدارة (اختياري)
scripts/                          بناء محلي + قياس في QEMU
```

## ١) رفع المشروع على GitHub
1. اعمل ريبو جديد عندك على GitHub (عام أفضل — البناء عليه مجاني بالكامل).
2. ارفع محتويات المجلد ده كلها زي ما هي (بما فيها مجلد `.github`).
3. من Settings → Actions → General: خلي `Workflow permissions` على **Read and write**.

## ٢) تشغيل البناء
1. افتح تبويب **Actions**.
2. اختار **Build Hook OS ISO** → **Run workflow**.
3. استنى ٢٥–٤٥ دقيقة (البناء + اختبار الإقلاع في QEMU).

في آخر كل بناء هتلاقي:
- **Release** اسمه `hook-os-build-<رقم>` فيه ملف الأيزو (حد ٢ جيجا للملف، تحميل بلا حدود).
- **Artifact** اسمه `hook-os-test` فيه: سكرين شوت لقائمة الإقلاع وسطح المكتب، تقرير فيه الحجم وعدد الباكدجات والرام، وسجل الإقلاع كامل.

لو اختبار الإقلاع في QEMU فشل (مفيش `HOOK-OS-REPORT` في السيريال)، البناء بيفشل ومش بيتعمل Release، لكن الـArtifact بيتحمّل برضه فيه الصور والسجل والتقرير عشان تعرف السبب.

## ٣) حرق الفلاشة
- **Rufus** (ويندوز): اختار الأيزو → GPT/UEFI → **Start** → لو سأل: **Write in DD mode**.
- **Ventoy** (أسهل): انسخ ملف الأيزو زي ما هو على الفلاشة.
- **Linux/macOS**: `sudo dd if=hook-os.iso of=/dev/sdX bs=4M status=progress oflag=sync`

## ٤) الإقلاع والتثبيت
1. من الـBIOS اختار الإقلاع من الفلاشة (ممكن تحتاج تعطّل Secure Boot).
2. القائمة بتستنى اختيارك ومش بتختار لوحدها (عشان التثبيت بيمسح الديسك).
   - الكلام في القائمة بالإنجليزي لأن محمّل الإقلاع مش بيرسم العربي متصل: `Install Hook OS - erases the whole disk` و`Try Hook OS - live, nothing is changed`.
3. **السطر الأول: Install** — بيمسح القرص كله ويثبت لوحده من غير أي أسئلة. لو الجهاز فيه أكتر من قرص، هيظهرلك سؤال تختار منه القرص اللي التثبيت هيتمسح (وده أمان عشان مايمسحش قرص غلط).
4. **السطر التاني: Try** — بيقلع من الفلاشة من غير ما يلمس الديسك (ده اللي بيتجرب في البناء الآلي).

## ٥) أول دخول
- المستخدم: `hook` — الباسورد المؤقت: `hook`
- أول ما تسجّل الدخول، هتفتح شاشة طرفية تطلب منك باسورد جديد. غيّره على طول (أو اكتب `passwd` في أي وقت).

## ٦) بعد التثبيت
- أيقونة **نظام إدارة هوك** على الديسكتوب بتفتح البرنامج لو موجود، وغير كده بتفتح لوحة تحكم الموقع.
- التحديث: `hook-update` في الترمنال (تحديث النظام + البرنامج).
- تحديثات أمنية تلقائية شغالة من غير تدخل.

## ٧) إضافة برنامج الإدارة
حط ملف البرنامج التنفيذي في `app/hook-admin` (لينكس 64-bit) وارفعه؛ البناء هيتعرف عليه ويحطه في `/opt/hook/hook-admin` وأيقونة الديسكتوب هتفتحه.

## ٨) تغييرات شائعة
- **باكدج زيادة**: ضيفه في `live-build/config/package-lists/hook-core.list.chroot`.
- **باكدج بيتشال**: ضيفه لقائمة الحذف في `live-build/config/hooks/live/0200-hook-trim.hook.chroot`.
- **خلفية/لوجو**: استبدل الصور في `live-build/config/includes.chroot/usr/share/wallpapers/hook-os/` و`live-build/config/includes.chroot/usr/share/plymouth/themes/hook/` (وفي `live-build/config/includes.binary/boot/grub/themes/hook/` لثيم GRUB).
- **إعدادات التثبيت**: `live-build/config/includes.installer/preseed.cfg` (ولو غيّرته غيّر كمان النسخة اللي في `live-build/config/includes.binary/preseed.cfg` — لازم يبقوا متطابقين).

## ٩) إضافات اتطلبت (٢٦ ديسمبر) — إيه اللي في النظام وإيه اللي في البرنامج
| الطلب | في النظام | في البرنامج |
|---|---|---|
| إشعار طلب جديد بصوت + دوسة تفتح الطلب | `lxqt-notificationd` + `libnotify-bin` + `pipewire` + `pipewire-pulse` + `pipewire-alsa` + `wireplumber` + `pavucontrol-qt` (صوت) | البرنامج بيبعت الإشعار بالأكشن |
| وضع أوفلاين + مزامنة أول ما النت يرجع | `NetworkManager` dispatcher بينادي `hook-admin --sync` | طابور تعديلات محلي + مزامنة |
| باك أب يومي + snapshot قبل التحديث | `hook-backup` و`hook-snapshot` (timers يومية + apt hook) | — |
| بحث سريع Ctrl+K | — | فهرس محلي (SQLite) |
| طباعة البوليصة والفاتورة | `cups` + `cups-filters` شغالين | بيطبع مباشرة |
| تحديث من غير طرفية | `hook-update` (pkexec) + أيقونة في المنيو | تحديث ذاتي |
| قفل الشاشة بعد خمول | `light-locker` + `hook-idle` (١٠ دقايق) + `x11-xserver-utils` (أمر `xset`) | — |
| أيقونة الصوت والشبكة والبطارية في الشريط | `pavucontrol-qt` + `nm-tray` + `lxqt-powermanagement` | — |
| شبكة صور المنتجات | — | thumbnail محلي + الصورة الكاملة عند الفتح |

أوامر سريعة: `hook-backup` (نسخة دلوقتي)، `hook-snapshot` (snapshot دلوقتي)، `hook-update` (تحديث)، والنسخ بتتحفظ في `/var/backups/hook`.

## ١٠) لو أول بناء وقف
| العرض | السبب الغالب | الحل |
|---|---|---|
| `unrecognized option` في خطوة lb config | اسم خيار غلط | الخيارات كلها اتطابقت مع كود live-build 20250505+deb13u1 |
| `Unable to locate package` | اسم باكدج | كل الباكدجات في `hook-core.list.chroot` اتطابقت مع فهرس trixie الرسمي (main + non-free-firmware) |
| المثبّت بيقف عند محمّل الإقلاع | `grub-installer/bootdev` | خليها `default` أو اسم الديسك الصح |
| شاشة سودا بعد الإقلاع | كارت الشاشة | جرّب `Try` وابعت `serial.log` |
| مفيش سكرين شوت في الـartifact | QEMU بطيء | زوّد وقت الانتظار في الوركفلو |

## ملاحظات
- التثبيت بيمسح الديسك بالكامل — مفيش dual boot.
- القياسات اللي في التقرير بتتم على ٢ جيجا رام في QEMU (جلسة live)؛ القياس الفعلي بعد التثبيت على اللابتوب لسه محتاج تجربة منك.
- **أول بناء كامل نجح في CI** (Run #4، Release `hook-os-build-4`): `lb build` + اختبار الإقلاع في QEMU + التقرير. القياسات اللي في `report.md`: أيزو ١.٤ جيجا (فوق هدف ٩٠٠ ميجا)، ٧٠٩ باكدجات، نواة `6.12.122+deb13-amd64`، رام مستخدمة ٢٤٩ ميجا من ١٩٧١، وقت إقلاع ٧٨ ثانية. التثبيت الفعلي على اللابتوب والتجربة الحقيقية لسه محتاجين تجربة منك.

## ١١) تحديث الواجهة (٢٨ ديسمبر) — إيه الجديد
- **تثبيت أوتوماتيك أوفلاين**: `preseed` بقى بيقفل الواي فاي (`netcfg/enable false`) وبيمنع أي محمّل شبكة أو مرايا apt، والنسختين (installer + binary) متطابقتين. سطور الـ serial (`console=ttyS0,115200`) موجودة في `--bootappend-install`.
- **هوية الإقلاع**: Plymouth ثيم `hook` (`.config/plymouthd.conf` + إعادة بناء initramfs) + ثيم GRUB للنسخة المثبتة كمان (`/boot/grub/themes/hook` + `/etc/default/grub.d/90-hook.cfg`).
- **ثيمات Hook**: `Hook` + `Hook-Dark` في `/usr/share/themes` (GTK2/GTK3 + Openbox)، خط Noto Sans Arabic، أيقونات elementary، التبديل بأمر `hook-theme light|dark|toggle` (بيعيد تشغيل الشريط وسطح المكتب).
- **ودجتس سطح المكتب**: `hook-desktop` (QML بـ `QT_QUICK_BACKEND=software` من غير كارت شاشة) — ساعة كبيرة + تاريخ ميلادي وهجري + طقس القاهرة (Open-Meteo) + حالة الجهاز (معالج/رام/بطارية/شبكة/صوت) بألوان Hook ووضع غامق. الخلفية بتترسم جوه الودجت وبقى فيه تعطيل لـ pcmanfm desktop عشان مفيش أيقونات تكسر الشكل.
- **الشريط (Panel)**: تحت 48px — قائمة Hook، اختصارات (المتصفح، الملفات، الطرفية، Hook Admin، الإعدادات)، التاسكات، صينية النظام (واي فاي/بلوتوث/صوت/بطارية)، الساعة.
- **مركز الإعدادات `hook-settings`**: أقسام (المظهر، الشاشة والإضاءة، الصوت، الشبكة والبلوتوث، اللغة، التاتش والكيبورد، الطاقة والقفل، النظام والتحديث). بيتحكم فعليًا في الإضاءة (`brightnessctl`/`xrandr`)، الصوت (`wpctl`/PipeWire)، الكتم، الثيم، اللغة (`hook-lang ar|en`)، الواي فاي (`nm-connection-editor`)، البلوتوث (تشغيل/إيقاف + `blueman-manager`)، التاتش باد، قفل الشاشة، التحديث والنسخ الاحتياطي.
- **الواي فاي والبلوتوث**: `nm-tray` في الصينية + `bluez` + `blueman`. تم شيل البلوتوث من قائمة الحذف في `0200-hook-trim` وتفعيل `bluetooth.service`.
- **التاتش**: تفعيل النقر باللمس (`Tapping`) والسحب، إعدادات `hook-touch` (نقر باللمس + التمرير الطبيعي) من الإعدادات، وكيبورد على الشاشة `onboard` بيظهر تلقائيًا لو فيه شاشة تاتش (أو من الإعدادات).
- **قفل الشاشة**: `dm-tool lock` (شاشة قفل LightDM بثيم Hook) بعد 10 دقايق خمول عن طريق `xss-lock` + `hook-idle`، وبديل `i3lock`.
- **المتصفح**: `hook-browser` = Firefox ESR بسياسات `/etc/firefox-esr/policies.json` (الصفحة الرئيسية = المتجر، بدون تتبع/توصيات، روابط محفوظة لـ Hook) + عربي `firefox-esr-l10n-ar` + `xdg-utils` + `mimeapps.list`.
- **Hook Admin** (`/opt/hook/admin/index.html` بيفتح في وضع التطبيق): دخول بنفس حساب الموقع، مؤشرات (جديد/مستني الشحن/مؤكد/خرج للتوصيل/القيمة/المتبقي)، تبويبات للحالات، بحث سريع، كارت لكل طلب (عميل/شحن/أصناف/حساب) مع تغيير الحالة، تأكيد بضغطة، طباعة فاتورة وبوليصة شحن، **صوت للطلب الجديد + بانر "افتح الطلب" + إشعار سطح مكتب**، حفظ آخر الطلبات للعمل أوفلاين، وطابور تعديلات بيتبعت لوحده أول ما النت يرجع (كل 8 ثواني polling).
- **البحث السريع**: `Super+Space` بيفتح `lxqt-runner`، و`Ctrl+K` جوه Hook Admin. اختصارات: `Ctrl+Alt+L` قفل، `B` المتصفح، `A` الإدارة، `S` الإعدادات، `T` الطرفية، `E` الملفات.
- **الاختصارات/المتطلبات**: `lxqt-globalkeys` + `qml-qt6` + وحدات `qml6-module-*` + `plymouth` + `bluez`/`blueman` + `brightnessctl` + `xss-lock`/`i3lock` + `onboard` + `xdg-utils` + `desktop-file-utils` + `firefox-esr-l10n-ar` مضافة في `hook-core.list.chroot`.

ملفات جديدة مهمة: `usr/local/bin/{hook-desktop,hook-sysinfo,hook-settings,hook-theme,hook-lock,hook-browser,hook-action,hook-lang,hook-touch,hook-touch-keyboard}`، `usr/share/hook-os/{desktop,settings,themes}`، `opt/hook/admin/index.html`، `etc/xdg/autostart/hook-*.desktop`.
