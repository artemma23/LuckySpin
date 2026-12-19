<p align="center">
  <img src="docs/icon.png" width="160" alt="LuckySpin icon">
</p>

<h1 align="center">LuckySpin</h1>

<p align="center">
  Wheel of Fortune &amp; Randomizer for Resolume · Колесо фортуни та рандомайзер для Resolume
</p>

<p align="center">
  <img src="https://img.shields.io/badge/version-3.1-f6c445?style=for-the-badge" alt="version 3.1">
  <img src="docs/badges/resolume-7.svg" height="28" alt="Resolume Arena 7 supported">
  <img src="docs/badges/resolume-6.svg" height="28" alt="Resolume Arena 6 supported">
  <br>
  <img src="https://img.shields.io/badge/macOS-Apple_Silicon_%7C_Intel-000000?style=for-the-badge&logo=apple&logoColor=white" alt="macOS">
  <img src="https://img.shields.io/badge/Windows_10%2F11-x64-0078D6?style=for-the-badge&logo=windows&logoColor=white" alt="Windows">
</p>

<p align="center">
  Created by Artem Z. · 💬 <a href="https://t.me/artem2309">Telegram</a>
</p>

<p align="center">
  <a href="../../releases/latest"><b>⬇️ Download the latest version / Завантажити останню версію</b></a>
</p>

<p align="center">
  🇬🇧 <a href="#english">English</a> &nbsp;|&nbsp; 🇺🇦 <a href="#ukrainian">Українська</a>
</p>

<p align="center">
  <img src="docs/preview.png" width="720" alt="LuckySpin preview">
</p>

---

<a name="english"></a>
## 🇬🇧 English

A plugin for **Resolume Arena / Avenue 6 and 7** that picks a random winner from a list of names or photos — on a spinning
**wheel of fortune** or on a **randomizer card** where names shuffle, slow down and land on the winner.
Works on **macOS** (Apple Silicon and Intel) and **Windows** (64-bit).

### 🆕 What's new in 3.1
- 📞 **Phone numbers** as participants: `+380 (67) 412-89-34`, `0674128934`, `380 674128934`, `380674128934`, `8 067 …` — all shown in one style `+380 (67) 412-89-34`
- 🔢 **Number draw**: type a range like `1-100` into *Participants* — the wheel / randomizer draws a number (like a lottery)
- 🧾 **Mixed lists** of names and numbers in one column (names split over two lines, people without a number)
- ✉️ **E-mails** as participants, or a whole table *№ · First name · Last name · Phone · E-mail* — the plugin takes the names (or the phone / e-mail when there are no names)
- 👥 **Big lists, 100 – 500 – 1000+ people**: the wheel stays clean (names are shown while they are readable, then just coloured sectors with a clean centre), photos load in the background so Resolume never freezes

### 🆕 What's new in 3.0
- 🎡 **Wheel** and 🃏 **Randomizer** in one plugin — 1st press of *Spin Wheel* / *Randomize* switches the view, the next press starts the draw
- 📋 **Winners List** — the wheel / card fades into a numbered list of all winners
- 📋 Paste lists straight from **Google Sheets / Excel** (into the *Participants* field or `participants.txt`); `.csv` files in Resolume 7
- 🖼️ Participant **photos**, the `Documents/LuckySpin` folder with live-updating `participants.txt`
- 🏆 Animated 3D trophy and emoji (can be turned off)
- 🔊 **Sound effects** — off by default (*Sound* + *Volume*)
- 🎚️ Clear control panel in 5 groups, Ukrainian / English
- ⚡ Fast: nothing is redrawn unless something changed (stable FPS)
- 🖥️ **Resolume 6 and 7**, macOS (Apple Silicon + Intel) and Windows

### ✅ Compatibility — which file do I need?

| | Resolume 7 (7.0.3+) | Resolume 6 |
|---|---|---|
| **macOS** (Apple Silicon / Intel) | `LuckySpin-Resolume7-macOS.zip` | `LuckySpin-Resolume6-macOS.zip` |
| **Windows 10/11** (64-bit) | `LuckySpin-Resolume7-Windows.zip` | `LuckySpin-Resolume6-Windows.zip` |

> Resolume 6 and 7 use different plugin standards (FFGL 1.6 and FFGL 2), so each version has its own file.
> Not sure which Resolume you have? Open Resolume → **Arena / Avenue → About**. Nothing else needs to be installed.

### 📦 Step 1 — Download
1. Open the [latest release](../../releases/latest) and download the file from the table above (under *Assets*)
2. Double-click the zip to unpack it

### 📂 Step 2 — Put the plugin into Resolume's folder

| | Mac — copy **WheelOfFortune.bundle** to | Windows — copy **VJOstrovWheelOfFortune.dll** to |
|---|---|---|
| **Resolume 7** | `~/Documents/Resolume Arena/Extra Effects/` | `Documents\Resolume Arena\Extra Effects\` |
| **Resolume 6** | `~/Documents/Resolume Arena 6/Extra Effects/` | `Documents\Resolume Arena 6\Extra Effects\` |

- Using **Avenue**? Replace `Arena` with `Avenue` in the path.
- Mac quick way: in Finder press **Cmd + Shift + G**, paste the path and press Enter.
- No **Extra Effects** folder? Create it. Have an older version there? Delete it first.

### 🔓 Step 3 — Allow the plugin (Mac only)
The plugin is not from the App Store, so macOS may block it. Open **Terminal** and run the line for your version:
```
# Resolume 7
xattr -dr com.apple.quarantine ~/Documents/Resolume\ Arena/Extra\ Effects/WheelOfFortune.bundle
# Resolume 6
xattr -dr com.apple.quarantine ~/Documents/Resolume\ Arena\ 6/Extra\ Effects/WheelOfFortune.bundle
```
If macOS still shows a warning: **System Settings → Privacy & Security**, scroll down and click **Open Anyway**.

### ▶️ Step 4 — Use it in Resolume
1. **Quit Resolume completely and open it again** (plugins are loaded only at startup)
2. Open the **Sources** tab → **Wheel of Fortune** and drag it onto a clip slot
3. Press **Spin Wheel** 🎡 or **Randomize** 🃏 once to switch to that view, press it again to start the draw
4. Press **Winners List** to show all winners of the session; press again to hide it

### 📝 Your list and photos — the `LuckySpin` folder
On first start the plugin creates a folder in your **Documents**:
```
Documents/LuckySpin/
├── participants.txt   ← one name per line
└── Photos/            ← photos of participants (jpg / png)
```
- Open **participants.txt** (TextEdit / Notepad), write the names, save — the wheel updates **within a second**, no need to touch Resolume
- Put photos into **Photos**. A photo named like a person (`Olena.jpg` for *Olena*) is shown with that name
- Turn on **Photos As List** (R6) / **List Source → Photos** (R7) to use every photo as a participant — the name is the file name
- Typing in the **Participants** field still works and has priority until you save the file again
- Want another file or folder? Resolume 7: pick it in **TXT Path** / **Photo Folder**. Resolume 6: type the path there

**Lists from Google Sheets / Excel** — just copy and paste:
- **straight into the Participants field** in Resolume: select the cells, **Cmd/Ctrl+C**, click the field, **Cmd/Ctrl+V**. Resolume squeezes the table into one line, but the plugin splits it back into people
- select the cells (one column with full names, or *First name* + *Last name* columns, even with the *№* column and the header row), **Copy**, paste into `participants.txt`, save. Numbers and headers are skipped, first and last names are joined automatically
- a comma list also works: `Olena Shevchuk, Andrii Petrenko, …`
- Resolume 7: you can also pick a `.csv` file (Excel / Sheets → *Download → CSV*) in **TXT Path**
- **phone numbers** work too, in any form: `+380 (67) 412-89-34`, `0674128934`, `380 674128934`, `380674128934` — one per line, in a column, or squeezed into one line by Resolume 6. They are shown as `+380 (67) 412-89-34`
- **a mixed list** also works: names and numbers in one column, a name split over two lines (*Олександр* / *Коваленко*), people without a number — every name and every number is a separate participant (a first name and a last name on two lines in a row stay one person). In a **table** (*Name* and *Phone* in one row) the row is one person and the name is shown
- **e-mails** work the same way. A table *№ · First name · Last name · Phone · E-mail* gives the names; copy only the *Phone* or *E-mail* column if you want to draw by number / e-mail

**Random number (1 – 100, 1 – 1000 …)**
- type a range into **Participants** (or `participants.txt`): `1-100`, `1 - 100`, `1..100`, `1 to 100`, `from 1 to 100`
- every number becomes a participant: spin the wheel or press *Randomize* — the drawn number is shown big; **No Repeats** removes numbers that already won

**Big lists (100 – 500 – 1000+ people)**
- up to about **100–150 people** (depends on *Size*) the names are written on the wheel (they get smaller with more people); with more, the wheel shows thin coloured sectors with a clean centre, and the winner appears in the banner
- for hundreds of people the **Randomizer** looks best: every name is shown full-size while they shuffle
- photos load in the background (Resolume keeps running); with hundreds of photos they are kept smaller to save memory — 500 photos take about 150 MB
- for long lists use `participants.txt` (or **TXT Path**) instead of the text field — it is easier to edit and has no length limits

> Text files must be saved as **UTF-8** (default in TextEdit "Plain Text" and in Notepad).

<p align="center"><img src="docs/winners-list.png" width="600" alt="Winners List"></p>

### 🎛️ Control panel

| Group | Parameter | What it does |
|---|---|---|
| **1. List** | Participants | names separated by comma, semicolon or new line |
| | TXT Path / Photo Folder | another list file / photo folder (instead of `Documents/LuckySpin`) |
| | Photos As List | every photo becomes a participant, the name is the file name |
| **2. Control** | **Spin Wheel** | 1st press: switch to the wheel · next press: spin |
| | **Randomize** | 1st press: switch to the randomizer card · next press: shuffle |
| | **Reset** | bring everyone back and clear the winners |
| | **Winners List** | switch: the wheel / card fades out and the numbered list of winners fades in. While it is on, the list comes back by itself 2.5 s after every draw; the next Spin Wheel / Randomize hides it again |
| **3. Options** | No Repeats | the winner leaves the list before the next draw |
| | Show Winner / Banner On Top | winner banner; at the top instead of the bottom (wheel) |
| | Confetti / Emoji | confetti; animated 3D trophy 🏆 and emoji 🎉🥳🤩👏💯 |
| | **Sound** / Volume | sound effects — **off by default**: wheel clicks, soft card-flip sound in the randomizer, fanfare for the winner, chime when the winners list appears |
| | Duration / Speed | 2–20 s / 2–12 (more = faster) |
| **4. Look** | Size, Position X / Y, Font Size | size and position on screen |
| | Palette, Hue Shift | Classic / Luxury / Mono / Bright and colour shift |
| | Sector Lines, Background | lines between sectors; transparent (0) … black (1) |
| **5. Language** | Language | Ukrainian / English text on screen (titles *WHEEL OF FORTUNE* / *RANDOMIZER*) |

A press of **Spin Wheel** or **Randomize** during a running draw is ignored.

**Resolume 6** has no drop-down lists, groups or file pickers, so there **Palette** and **Language** are sliders
(the chosen name is shown next to them), **Duration** and **Speed** are 0…1 sliders with the real value shown next to them,
and **TXT Path / Photo Folder** are text fields — easiest is to use the `Documents/LuckySpin` folder.

### 💡 Tips
- Map **Spin Wheel**, **Randomize** and **Winners List** to keys or MIDI buttons: right-click the parameter in Resolume
- **Sound** plays through the computer's default audio output (macOS / Windows sound settings), not through Resolume's audio mixer
- **Background** at 0 keeps the background transparent, so you can put the wheel over any video
- Added the plugin to a composition before this version? Remove the clip and drag **Wheel of Fortune** in again — the panel has changed

### 🚀 Features
- 🎡 **Wheel** — classic wheel with a pointer; winner banner and winner photo in the centre
- 🃏 **Randomizer** — rotating rays card; names/photos shuffle, slow down, and the last name shown is always the winner
- 📋 **Winners List** — the wheel / card fades into a numbered list of all winners (with photos)
- 🏆 Animated 3D trophy and emoji; next to the winners title two different victory emoji change every few seconds (can be turned off)
- 📝 Live list from `Documents/LuckySpin/participants.txt`, photos from `Documents/LuckySpin/Photos`
- 🎊 Confetti, no repeats mode, 4 palettes, Ukrainian / English
- 🔊 Built-in sound effects (synthesized, no sample files), off by default

<details>
<summary>🛠️ Build from source (for developers)</summary>

All four builds are made from Linux or macOS with [Zig](https://ziglang.org) as a cross-compiler:
```
pip install ziglang
./scripts/build.sh
```
The script downloads the [Resolume FFGL SDK](https://github.com/resolume/ffgl) (FFGL 2 for Resolume 7 and the last FFGL 1.6
state of the same repository for Resolume 6), GLEW / GLee and the Khronos OpenGL headers, and writes
`build/LuckySpin-Resolume{7,6}-{macOS,Windows}.zip`. One source file, `src/WheelOfFortune.cpp`, builds both versions
(`-DFFGL16` selects Resolume 6: OpenGL 2.1 / GLSL 1.20). `scripts/render_test.cpp` renders frames without Resolume or a GPU.
Third-party: FFGL SDK, stb (public domain / MIT), GLEW, GLee, [Microsoft Fluent Emoji](https://github.com/microsoft/fluentui-emoji) and [Fluent Emoji Animated](https://github.com/microsoft/fluentui-emoji-animated) (MIT, © Microsoft Corporation).
</details>

---

<a name="ukrainian"></a>
## 🇺🇦 Українська

Плагін для **Resolume Arena / Avenue 6 і 7**, який випадково вибирає переможця зі списку імен або фото. Вибір відбувається
на **колесі фортуни**, що обертається, або на **картці рандомайзера**, де імена швидко перебираються, сповільнюються
і зупиняються на переможці. Працює на **macOS** (Apple Silicon та Intel) і **Windows** (64-bit).

### 🆕 Що нового у 3.1
- 📞 **Номери телефонів** як учасники: `+380 (67) 412-89-34`, `0674128934`, `380 674128934`, `380674128934`, `8 067 …` — усі показуються в одному вигляді `+380 (67) 412-89-34`
- 🔢 **Розіграш чисел**: впишіть діапазон, наприклад `1-100`, у *Participants* — колесо / рандомайзер вибере число (як лотерея)
- 🧾 **Змішані списки**: імена й номери в одному стовпці (ім'я на двох рядках, люди без номера)
- ✉️ **Пошта (e-mail)** як учасники, або ціла таблиця *№ · Ім'я · Прізвище · Телефон · Email* — плагін бере імена (або телефон / пошту, якщо імен немає)
- 👥 **Великі списки, 100 – 500 – 1000+ людей**: колесо лишається охайним (імена видно, поки їх можна прочитати, далі — кольорові сектори з чистим центром), фото вантажаться у фоні, тож Resolume не зависає

### 🆕 Що нового у 3.0
- 🎡 **Колесо** і 🃏 **Рандомайзер** в одному плагіні: перше натискання *Spin Wheel* / *Randomize* перемикає вигляд, наступне запускає розіграш
- 📋 **Winners List**: колесо чи картка плавно змінюється пронумерованим списком усіх переможців
- 📋 Списки можна вставляти прямо з **Google Таблиць / Excel** (у поле *Participants* або в `participants.txt`); `.csv` файли в Resolume 7
- 🖼️ **Фото** учасників і папка `Документи/LuckySpin` з `participants.txt`, який оновлюється наживо
- 🏆 Анімований 3D-кубок та емодзі (можна вимкнути)
- 🔊 **Звукові ефекти**, за замовчуванням вимкнені (*Sound* + *Volume*)
- 🎚️ Зрозуміла панель керування з 5 груп, українська / англійська
- ⚡ Швидкодія: нічого не перемальовується без змін (стабільний FPS)
- 🖥️ **Resolume 6 і 7**, macOS (Apple Silicon + Intel) і Windows

### ✅ Сумісність: який файл мені потрібен?

| | Resolume 7 (7.0.3+) | Resolume 6 |
|---|---|---|
| **macOS** (Apple Silicon / Intel) | `LuckySpin-Resolume7-macOS.zip` | `LuckySpin-Resolume6-macOS.zip` |
| **Windows 10/11** (64-bit) | `LuckySpin-Resolume7-Windows.zip` | `LuckySpin-Resolume6-Windows.zip` |

> Resolume 6 і 7 використовують різні стандарти плагінів (FFGL 1.6 і FFGL 2), тому для кожної версії свій файл.
> Не знаєте, яка у вас версія? Відкрийте Resolume → **Arena / Avenue → About**. Нічого додатково встановлювати не треба.

### 📦 Крок 1 — Завантажте
1. Відкрийте [останній реліз](../../releases/latest) і завантажте файл з таблиці вище (розділ *Assets*)
2. Двічі клацніть по zip, щоб розпакувати

### 📂 Крок 2 — Покладіть плагін у папку Resolume

| | Mac: скопіюйте **WheelOfFortune.bundle** у | Windows: скопіюйте **VJOstrovWheelOfFortune.dll** у |
|---|---|---|
| **Resolume 7** | `~/Documents/Resolume Arena/Extra Effects/` | `Документи\Resolume Arena\Extra Effects\` |
| **Resolume 6** | `~/Documents/Resolume Arena 6/Extra Effects/` | `Документи\Resolume Arena 6\Extra Effects\` |

- Якщо у вас **Avenue**, замініть у шляху `Arena` на `Avenue`.
- Швидкий спосіб на Mac: у Finder натисніть **Cmd + Shift + G**, вставте шлях і натисніть Enter.
- Якщо папки **Extra Effects** немає, створіть її. Якщо там є стара версія плагіна, спершу видаліть її.

### 🔓 Крок 3 — Дозвольте плагін (тільки Mac)
Плагін не з App Store, тому macOS може його заблокувати. Відкрийте **Термінал** і виконайте рядок для своєї версії:
```
# Resolume 7
xattr -dr com.apple.quarantine ~/Documents/Resolume\ Arena/Extra\ Effects/WheelOfFortune.bundle
# Resolume 6
xattr -dr com.apple.quarantine ~/Documents/Resolume\ Arena\ 6/Extra\ Effects/WheelOfFortune.bundle
```
Якщо попередження все одно з'являється: **Системні параметри → Конфіденційність і безпека**, прокрутіть вниз
і натисніть **«Усе одно відкрити»**.

### ▶️ Крок 4 — Користуйтеся в Resolume
1. **Повністю закрийте Resolume й відкрийте знову** (плагіни завантажуються тільки під час запуску)
2. Відкрийте вкладку **Sources** → **Wheel of Fortune** і перетягніть його на клітинку кліпу
3. Натисніть **Spin Wheel** 🎡 або **Randomize** 🃏 один раз, щоб перемкнутися на цей вигляд, і ще раз, щоб запустити розіграш
4. Натисніть **Winners List**, щоб показати всіх переможців сесії. Натисніть ще раз, щоб сховати

### 📝 Ваш список і фото: папка `LuckySpin`
Під час першого запуску плагін створює в **Документах** папку:
```
Документи/LuckySpin/
├── participants.txt   ← одне ім'я в рядку
└── Photos/            ← фото учасників (jpg / png)
```
- Відкрийте **participants.txt** (TextEdit / Блокнот), впишіть імена й збережіть. Колесо оновиться **протягом секунди**, у Resolume нічого натискати не треба
- Покладіть фото в **Photos**. Фото з назвою як у людини (`Олена.jpg` для *Олена*) показується з цим ім'ям
- Увімкніть **Photos As List** (R6) або **List Source → Photos** (R7), щоб кожне фото стало учасником, а ім'я бралося з назви файлу
- Імена можна й далі вписувати в поле **Participants**: воно має пріоритет, доки ви знову не збережете файл
- Потрібен інший файл чи папка? У Resolume 7 виберіть їх у **TXT Path** / **Photo Folder**. У Resolume 6 впишіть туди шлях

**Списки з Google Таблиць / Excel** — просто скопіюйте й вставте:
- **прямо в поле Participants** у Resolume: виділіть клітинки, **Cmd/Ctrl+C**, клацніть у поле, **Cmd/Ctrl+V**. Resolume стискає таблицю в один рядок, але плагін сам розбирає її назад на людей
- виділіть клітинки (один стовпець з повними іменами або стовпці *Ім'я* + *Прізвище*, навіть разом зі стовпцем *№* і заголовком), **Копіювати**, вставте в `participants.txt` і збережіть. Номери й заголовки пропускаються, ім'я та прізвище з'єднуються автоматично
- список через кому теж підходить: `Олена Шевчук, Андрій Петренко, …`
- у Resolume 7 можна вибрати `.csv` файл (Excel / Таблиці → *Завантажити → CSV*) у **TXT Path**
- **номери телефонів** теж підходять у будь-якому вигляді: `+380 (67) 412-89-34`, `0674128934`, `380 674128934`, `380674128934` — кожен з нового рядка, стовпцем або стиснуті Resolume 6 в один рядок. Показуються як `+380 (67) 412-89-34`
- **змішаний список** теж підходить: імена й номери в одному стовпці, ім'я на двох рядках (*Олександр* / *Коваленко*), люди без номера — кожне ім'я і кожен номер стає окремим учасником (ім'я та прізвище на двох рядках поспіль лишаються однією людиною). У **таблиці** (*Ім'я* і *Телефон* в одному рядку) рядок — це одна людина, показується ім'я
- **пошта (e-mail)** працює так само. З таблиці *№ · Ім'я · Прізвище · Телефон · Email* беруться імена; скопіюйте лише стовпець *Телефон* або *Email*, якщо розігруєте за номером / поштою

**Випадкове число (1 – 100, 1 – 1000 …)**
- впишіть діапазон у **Participants** (або в `participants.txt`): `1-100`, `1 - 100`, `1..100`, `від 1 до 100`
- кожне число стає учасником: крутіть колесо або натисніть *Randomize* — випале число показується великим; **No Repeats** прибирає числа, які вже виграли

**Великі списки (100 – 500 – 1000+ людей)**
- приблизно до **100–150 людей** (залежить від *Size*) імена пишуться на колесі (що більше людей, то дрібніше); далі колесо показує тонкі кольорові сектори з чистим центром, а переможець з'являється на плашці
- для сотень людей найкраще виглядає **Рандомайзер**: кожне ім'я під час перебору показується великим
- фото вантажаться у фоні (Resolume працює далі); коли фото сотні, вони зберігаються меншими, щоб не займати пам'ять — 500 фото ≈ 150 МБ
- для довгих списків краще `participants.txt` (або **TXT Path**), а не текстове поле: його легше редагувати і там немає обмежень на довжину

> Текстові файли треба зберігати в кодуванні **UTF-8**: так зберігає Блокнот і TextEdit у режимі «Простий текст».

<p align="center"><img src="docs/winners-list.png" width="600" alt="Winners List"></p>

### 🎛️ Панель керування

| Група | Параметр | Що робить |
|---|---|---|
| **1. List** | Participants | імена через кому, крапку з комою або з нового рядка |
| | TXT Path / Photo Folder | інший файл зі списком / інша папка з фото (замість `Документи/LuckySpin`) |
| | Photos As List | кожне фото стає учасником, ім'я береться з назви файлу |
| **2. Control** | **Spin Wheel** | 1-ше натискання: перемкнути на колесо · наступне: крутнути |
| | **Randomize** | 1-ше натискання: перемкнути на картку рандомайзера · наступне: перемішати |
| | **Reset** | повернути всіх і очистити переможців |
| | **Winners List** | перемикач: колесо чи картка плавно зникає, і з'являється пронумерований список переможців. Поки перемикач увімкнено, список сам з'являється через 2,5 с після кожного розіграшу, а наступне натискання Spin Wheel / Randomize знову його ховає |
| **3. Options** | No Repeats | переможець прибирається зі списку перед наступним розіграшем |
| | Show Winner / Banner On Top | плашка переможця; вгорі замість низу (для колеса) |
| | Confetti / Emoji | конфетті; анімований 3D-кубок 🏆 та емодзі 🎉🥳🤩👏💯 |
| | **Sound** / Volume | звукові ефекти, **за замовчуванням вимкнені**: тріскачка колеса, тихий «шурх» карток у рандомайзері, фанфари для переможця, дзвіночок для списку переможців |
| | Duration / Speed | 2–20 с / 2–12 (більше = швидше) |
| **4. Look** | Size, Position X / Y, Font Size | розмір і положення на екрані |
| | Palette, Hue Shift | Classic / Luxury / Mono / Bright і зсув кольорів |
| | Sector Lines, Background | лінії між секторами; прозорий (0) … чорний (1) фон |
| **5. Language** | Language | українські чи англійські написи на екрані (заголовки *КОЛЕСО ФОРТУНИ* / *РАНДОМАЙЗЕР*) |

Якщо натиснути **Spin Wheel** чи **Randomize** під час розіграшу, натискання ігнорується.

**У Resolume 6** немає випадних списків, груп і вибору файлів. Тому там **Palette** і **Language** — повзунки, поруч показано вибрану назву.
**Duration** і **Speed** — повзунки 0…1, поруч показано реальне значення. **TXT Path / Photo Folder** — текстові поля,
найпростіше користуватися папкою `Документи/LuckySpin`.

### 💡 Поради
- На **Spin Wheel**, **Randomize** і **Winners List** можна призначити клавіші або MIDI-кнопки: правий клік по параметру в Resolume
- **Sound** грає через стандартний звуковий вихід комп'ютера (налаштування звуку macOS / Windows), а не через аудіомікшер Resolume
- Якщо **Background** = 0, фон прозорий, і колесо можна накласти на будь-яке відео
- Якщо плагін уже стояв у композиції з попередньої версії, видаліть кліп і перетягніть **Wheel of Fortune** заново, бо панель змінилася

### 🚀 Можливості
- 🎡 **Колесо**: класичне колесо зі стрілкою, плашка переможця і його фото в центрі
- 🃏 **Рандомайзер**: картка з променями, що обертаються. Імена й фото перебираються й сповільнюються, і останнім завжди показується переможець
- 📋 **Winners List**: колесо чи картка плавно змінюється пронумерованим списком усіх переможців (з фото)
- 🏆 Анімований 3D-кубок і емодзі; біля заголовка списку переможців два різні переможні емодзі змінюються кожні кілька секунд (можна вимкнути)
- 📝 Список береться з `Документи/LuckySpin/participants.txt` і оновлюється наживо, фото — з `Документи/LuckySpin/Photos`
- 🎊 Конфетті, режим без повторів, 4 палітри, українська / англійська
- 🔊 Вбудовані звукові ефекти (синтезовані, без звукових файлів), за замовчуванням вимкнені

<details>
<summary>🛠️ Збирання з коду (для розробників)</summary>

Усі чотири версії збираються з Linux або macOS. Як кросс-компілятор використовується [Zig](https://ziglang.org):
```
pip install ziglang
./scripts/build.sh
```
Скрипт завантажує [Resolume FFGL SDK](https://github.com/resolume/ffgl) (FFGL 2 для Resolume 7 і останню версію FFGL 1.6
з того самого репозиторію для Resolume 6), GLEW / GLee і заголовки OpenGL від Khronos, а потім створює
`build/LuckySpin-Resolume{7,6}-{macOS,Windows}.zip`. Обидві версії збираються з одного файлу `src/WheelOfFortune.cpp`:
прапорець `-DFFGL16` вмикає режим Resolume 6 (OpenGL 2.1 / GLSL 1.20). `scripts/render_test.cpp` рендерить кадри без
Resolume і без GPU. Сторонні компоненти: FFGL SDK, stb (public domain / MIT), GLEW, GLee, [Microsoft Fluent Emoji](https://github.com/microsoft/fluentui-emoji) and [Fluent Emoji Animated](https://github.com/microsoft/fluentui-emoji-animated) (MIT, © Microsoft Corporation).
</details>
