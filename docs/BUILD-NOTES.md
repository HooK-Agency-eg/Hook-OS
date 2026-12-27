# Hook OS — ملاحظات التحقق والإصلاح

آخر تحديث: ٢٧ ديسمبر ٢٠٢٦. الملف ده بيوضح إيه اللي اتأكدنا منه بالفعل، وإيه اللي لسه ما اتشغّلش.

## اللي لسه ما اتشغّلش (مهم)
- **`lb build` متشغّلش** في البيئة اللي اتعدّل فيها المشروع (ويندوز، مفيش WSL/Docker/KVM). الأيزو نفسه لسه محتاج يتعمل من GitHub Actions أو من جهاز Debian 13.
- **اختبار QEMU الفعلي متشغّلش**: حجم الديسك النهائي، الرام بعد الإقلاع، أول دخول، التثبيت التلقائي، الطباعة، الصوت، الشبكة — كلها محتاجة أول بناء حقيقي.
- اللي **اتعمل** هنا: مراجعة الملفات، مطابقة أسماء الباكدجات والاعتماديات على فهرس trixie الرسمي (`Packages-main.xz` + `contrib` + `non-free` + `non-free-firmware`)، فحص قواعد التقسيم من udeb `partman-auto`، وفحص كود `live-build` 20250505+deb13u1.

## الباكدجات (`live-build/config/package-lists/hook-core.list.chroot`)
- **٧٦ باكدج جذر**، كلهم موجودين في فهرس trixie (main + non-free-firmware).
- تم رفض **`fonts-noto-naskh-arabic`** (مش موجود في trixie)؛ خطوط `NotoNaskhArabic-*.ttf` و`NotoSansArabic-*.ttf` موجودة فعلًا جوه **`fonts-noto-core`**.
- `--apt-recommends false` معناه إن الـRecommends مبتتثبتش، وده كان سايب ثقوب:
  - **`user-setup`**: `live-config` بيعتمد عليه كـRecommends؛ من غيره `0030-user-setup` مش بيعمل مستخدم `hook` ولا الأوتو لوجين. اتضاف صراحة.
  - **`x11-xserver-utils`**: فيه `xset` اللي `hook-idle` بينده عليه.
  - **`nm-tray`** (`lxqt-panel` Recommends): أيقونة الشبكة/الواي فاي في الشريط.
  - **`lxqt-powermanagement`** (`lxqt-session` Recommends): البطارية وإغلاق الغطاء.
  - **`pavucontrol-qt`**: واجهة الصوت.
  - **`pipewire-alsa`**: دعم تطبيقات ALSA على PipeWire.
  - **`adwaita-icon-theme`** كتحقق صريح (موجود أصلًا ضمن الاعتماديات).
- **مصيدة PulseAudio**: `pavucontrol-qt` بيعتمد `pulseaudio | pipewire-pulse`، لكن `pipewire-alsa` فيه `Conflicts: pulseaudio` و`pipewire-pulse` مطلوب صراحة، فـapt بيلزم بحل الـ`pipewire-pulse` ومش بيثبت `pulseaudio`.
- **حساب الإغلاق (Depends + Pre-Depends فقط، بدون Recommends)**: ٦٣٢ باكدج، صفر غير محلول، حجم مثبت تقريبي ١٧٣٨ ميجا. ده تقدير من الفهرس؛ العدد الفعلي (`dpkg-query`) بيتقاس في CI. هدف README اتظبط لـ«حوالي ٦٠٠–٦٥٠».
- **`hook-installer.list.chroot` اتمسح**: كان فيه udeb (`partman-auto`, `grub-installer`, `live-installer`...) في قائمة `.list.chroot`، وده مش صالح؛ `--debian-installer live` بيسحب `live-installer` والـudebs اللازمة لوحده.

## إعدادات التثبيت (`config/includes.installer/preseed.cfg` ونسختها في `includes.binary/`)
- **`chage -d 0 hook` اتشال**: كان بيخلي كلمة السر منتهية، وLightDM/بيئات X ممكن يفشلوا في تسجيل الدخول. بدله مؤشر `/home/hook/.config/hook-first-run` + سكربت `hook-first-run` في autostart أول دخول يطلب `passwd`. كلمة السر المؤقتة `hook`.
- **وصفة التقسيم**: بقت زي وصفة Debian الرسمية للـEFI:
  - قسم `biosgrub` بحجم 1 ميجا بشرط `$iflabel{ gpt }` — لازم لإقلاع BIOS على قرص GPT.
  - قسم EFI بحجم 512 ميجا بشرط `$iflabel{ msdos gpt }` مع `$primary{ }` — يشتغل على UEFI GPT وعلى أقراص MBR كمان (وعلى BIOS MBR بيتساب كقسم FAT عادي مش مؤذي).
  - قسم `ext4` واحد للجذر `/`، بدون swap (السواب zram).
- الـlate_command بيعمل: مجلد `.config` للمستخدم، ملفات المؤشرات (`hook-first-run` و`/var/lib/hook-installed`)، ومسح `50-hook-autologin.conf`.
- **ملاحظة قرص واحد/أكثر**: من كود `partman-auto` (`display.d/10initial_auto`): التثبيت التلقائي بالكامل بيشتغل لو `partman-auto/method=regular` وفيه قرص واحد ظاهر للمثبّت. لو فيه أكتر من قرص (مثلًا NVMe داخلي + فلاشة USB)، المثبّت بيسأل تختار القرص قبل التقسيم — مقصود عشان مايمسحش قرص غلط؛ مفيش `partman-auto/disk` ثابت في الـpreseed.

## الإقلاع
- **قالب GRUB**: سطر Install بقى `linux @KERNEL_DI@ @APPEND_DI@` بدل ما يعيد باراميترات الـpreseed بعد `--- quiet` (كانت مكررة وممكن تتصرف غلط). الباراميترات كلها في `--bootappend-install` في `auto/config`، و`preseed/file=/cdrom/preseed.cfg` فاضل زي ما هو.
- **`--bootappend-live` زوّد `console=ttyS0,115200`** عشان `/dev/ttyS0` يبقى مضمون في QEMU وتقرير الإقلاع (`HOOK-OS-REPORT`) يوصل للسيريال في CI. على اللابتوب ده مش بيأثر.
- **`/etc/issue`**: بقى `printf 'Hook OS 1.0 \n \l\n'` بدل `echo` (تصرف `echo` مع `\l` مختلف بين dash وbash، و`printf` بيطلع الشرطين صح لـagetty).
- **خدمات PipeWire**: `systemctl --global enable` لوحدات المستخدم (`pipewire.socket/service`, `pipewire-pulse.socket/service`, `wireplumber.service`) بدل `systemctl enable` بتاع النظام.
- **المؤقتات اليومية** (`hook-backup.timer`, `hook-snapshot.timer`): اتضاف `ConditionPathExists=/var/lib/hook-installed` عشان ما تشتغلش في الجلسة الحية من الرام.
- **`90-hook-sync`**: بيتأكد إن `/opt/hook/hook-admin` موجود ومستخدم `hook` موجود قبل ما ينادي `--sync`.

## CI (`.github/workflows/build-iso.yml`)
- **أهم إصلاح**: الشغل كله بقى في حاوية `debian:trixie`؛ لأن `ubuntu-latest` عندها `live-build` قديم (`3.0~a57`) مش فاهم خيارات trixie (`--debian-installer live`, `--bootappend-install`, `--apt-recommends`, `--firmware-chroot`). أدوات البناء كلها من trixie (أسماء الباكدجات اتطابقت مع الفهرس).
- `auto/build` بينادي `lb build noauto` (من غير `noauto` كان `lb build` يعيد تشغيل `auto/build` نفسه لا نهائيًا) وبيرجّع كود خروجه الحقيقي (بدل ما `tee` يخفي الفشل).
- **أول تشغيل CI (Run #1)**: فشل في خطوة `Build ISO` بسبب الاستدعاء الذاتي ده بالظبط (`Argument list too long`, exit code 126)؛ اتصلّح في الكوميت اللي بعده واتعاد التشغيل.
- **تاني تشغيل (Run #2)**: `lb bootstrap` نجح، لكن `lb chroot` فشل عند `mount /dev/pts` و`/proc` (`permission denied`، exit 32) لأن حاوية Actions العادية مفيهاش `CAP_SYS_ADMIN`؛ الحل إن الحاوية بقت `options: --privileged`.
- **تالت تشغيل (Run #3)**: الـchroot كله عدّى، وبعدين `lb binary_loadlin` فشل: `cp: cannot stat 'chroot/usr/share/doc/loadlin/manual.txt.gz'` لأن الهوك `0200-hook-trim` بيمسح `/usr/share/doc/*`. اتحل بـ`--loadlin false` في `auto/config` (loadlin أصلًا مش محتاجينه).
- **السكرين شوتس**: الوركفلو القديم كان بيصوّر سطح المكتب في `/tmp/shot.ppm` لكن بيحوّل `/tmp/shot-shot.ppm` (اسم غلط)، وكان بيرفع مسارات مطلقة زي `/tmp/serial.log` بره مساحة الشغل فمفيش لوج ولا صورة كانوا بيوصلوا للـArtifact. دلوقتي كل الملفات المؤقتة في `$Q` وبتتنقل لمساحة الشغل قبل الرفع: `screenshot-menu.png`, `screenshot-desktop.png`, `serial.log`.
- **فشل اختبار الإقلاع بقى يفشّل البناء** (اتشال `continue-on-error`/النجاح الصوري): لو `HOOK-OS-REPORT` مش موجود في السيريال، الخطوة بتفشل.
- **`Write report` و`upload-artifact` بقوا `if: always()`** عشان لو البناء أو الاختبار فشل برضه تلاقي السجل والتقرير، و**الـRelease مش بيتعمل غير عند النجاح** (`success()`)، وبـ`softprops/action-gh-release@v2` بدل `gh` (مش موجود في حاوية Debian).

## اختبارات محلية اتعملت على الملفات
- فحص صياغة ملفات الشل بـ`sh -n` (BusyBox ash 1.39) — ١٦ ملف، كلهم سليمين، LF ومن غير BOM.
- الباكدجات: `tools.py pkgs` طلع ٧٦ موجود / ٠ ناقص؛ سكربت الإغلاق طلع ٦٣٢ باكدج / ٠ غير محلول.
- بقت `preseed.cfg` في `includes.installer` و`includes.binary` متطابقتين (SHA-256 واحد) — يتراجع بعد أي تعديل.
- **ملحوظة**: مفيش اختبار إقلاع/تثبيت حقيقي؛ أول تشغيل لـWorkflow هو الاختبار الحقيقي.
