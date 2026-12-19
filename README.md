<p align="center">
  <img src="docs/icon.png" width="160" alt="LuckySpin icon">
</p>

<h1 align="center">LuckySpin</h1>

<p align="center">
  Wheel of Fortune &amp; Randomizer for Resolume · Колесо фортуни та рандомайзер для Resolume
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

A plugin for **Resolume Arena / Avenue 7** that picks a random winner from a list of names or photos — on a spinning
**wheel of fortune** or on a **randomizer card** where names shuffle, slow down and land on the winner.
Works on **macOS** (Apple Silicon and Intel) and **Windows** (64-bit).

### 📦 Step 1 — Download
1. Open the [latest release](../../releases/latest) and download the file for your computer (under *Assets*):
   - **Mac:** `WheelOfFortune-macOS.zip`
   - **Windows:** `WheelOfFortune-Windows.zip`
2. Double-click the zip to unpack it

> Mac: macOS 11 or newer, Apple Silicon (M1–M4) or Intel. Windows: Windows 10/11 64-bit. Nothing else to install.

### 📂 Step 2 — Put the plugin into Resolume's folder
- **Mac:** copy **WheelOfFortune.bundle** to
  ```
  ~/Documents/Resolume Arena/Extra Effects/
  ```
  Quick way: in Finder press **Cmd + Shift + G**, paste the path above and press Enter.
- **Windows:** copy **VJOstrovWheelOfFortune.dll** to
  ```
  Documents\Resolume Arena\Extra Effects\
  ```
- No **Extra Effects** folder? Create it. Have an older version there? Delete it first.

### 🔓 Step 3 — Allow the plugin (Mac only)
The plugin is not from the App Store, so macOS may block it. Open **Terminal** and run:
```
xattr -dr com.apple.quarantine ~/Documents/Resolume\ Arena/Extra\ Effects/WheelOfFortune.bundle
```
If macOS still shows a warning: **System Settings → Privacy & Security**, scroll down and click **Open Anyway**.

### ▶️ Step 4 — Use it in Resolume
1. **Quit Resolume completely and open it again** (plugins are loaded only at startup)
2. Open the **Sources** tab → **Wheel of Fortune** and drag it onto a clip slot
3. Type names into **Participants** (or load a `.txt` file with **TXT Path**)
4. Press **Spin** 🎉

### 🖼️ Photos
- **Photo Folder** — pick any photo in a folder; all `jpg`/`png` files from that folder are used
- **List Source → Photos** — every photo becomes a participant, the name is the file name (`Olena.jpg` → *Olena*)
- **List Source → Names** — names come from the list; a photo with the same name is attached automatically
  (if *Photo Folder* is empty, photos are looked up next to the `.txt` file)

### 💡 Tips
- Map **Spin** to a key or a MIDI button: right-click the parameter in Resolume
- **Remove Winner** = no repeats: the previous winner leaves the list before the next spin; **Reset** brings everyone back
- **Background** at 0 keeps the background transparent, so you can put the wheel over any video
- Text in `.txt` files must be saved as **UTF-8**

### 🚀 Features
- 🎡 **Wheel** mode — classic wheel with a pointer; winner banner and winner photo in the centre
- 🃏 **Randomizer** mode — rotating rays card, names/photos shuffle and slow down, trophy and recent winners
- 🖼️ Participant photos (phone photos are rotated correctly)
- 🎊 Confetti, smooth easing, duration 2–20 s, 2–12 turns
- 🎨 Palettes Classic / Luxury / Mono / Bright, hue shift, sector borders
- 📐 Size and position on screen, transparent or black background
- 🇺🇦 / 🇬🇧 on-screen language

<details>
<summary>🎛️ All parameters</summary>

| Parameter | What it does |
|---|---|
| Participants | names separated by comma, semicolon or new line |
| TXT Path | load the list from a `.txt` file (UTF-8) |
| Spin / Reset | start / restore the full list and clear the history |
| Show Winner, Winner Position | winner banner; bottom or top (wheel) |
| Confetti | confetti after the pick |
| Remove Winner | no repeats |
| Duration (s), Turns | 2–20 s, 2–12 turns |
| Font Size, Wheel Size, Position X/Y | text size, size and position |
| Palette, Hue Shift | colours |
| Sector Border | lines between wheel sectors |
| Background | transparent (0) … black (1) |
| Language | Ukrainian / English |
| Mode | Wheel / Randomizer |
| List Source, Photo Folder | where participants come from |
</details>

<details>
<summary>🛠️ Build from source (for developers)</summary>

Both platforms are built from Linux or macOS with [Zig](https://ziglang.org) as a cross-compiler:
```
pip install ziglang
./scripts/build.sh
```
The script downloads the [Resolume FFGL SDK](https://github.com/resolume/ffgl), GLEW and the Khronos OpenGL headers
and writes `build/WheelOfFortune-macOS.zip` and `build/WheelOfFortune-Windows.zip`.
`scripts/render_test.cpp` renders frames without Resolume or a GPU. Third-party: FFGL SDK, stb (public domain / MIT), GLEW.
</details>

---

<a name="ukrainian"></a>
## 🇺🇦 Українська

Плагін для **Resolume Arena / Avenue 7**, який випадково вибирає переможця зі списку імен або фото. Вибір відбувається
на **колесі фортуни**, що обертається, або на **картці рандомайзера**, де імена швидко перебираються, сповільнюються
і зупиняються на переможці. Працює на **macOS** (Apple Silicon та Intel) і **Windows** (64-bit).

### 📦 Крок 1 — Завантажте
1. Відкрийте [останній реліз](../../releases/latest) і завантажте файл для свого комп'ютера (розділ *Assets*):
   - **Mac:** `WheelOfFortune-macOS.zip`
   - **Windows:** `WheelOfFortune-Windows.zip`
2. Двічі клацніть по zip, щоб розпакувати

> Mac: macOS 11 або новіша, Apple Silicon (M1–M4) чи Intel. Windows: Windows 10/11, 64-bit. Нічого додатково встановлювати не треба.

### 📂 Крок 2 — Покладіть плагін у папку Resolume
- **Mac:** скопіюйте **WheelOfFortune.bundle** у
  ```
  ~/Documents/Resolume Arena/Extra Effects/
  ```
  Швидкий спосіб: у Finder натисніть **Cmd + Shift + G**, вставте шлях вище й натисніть Enter.
- **Windows:** скопіюйте **VJOstrovWheelOfFortune.dll** у
  ```
  Документи\Resolume Arena\Extra Effects\
  ```
- Якщо папки **Extra Effects** немає, створіть її. Якщо там є стара версія плагіна, спершу видаліть її.

### 🔓 Крок 3 — Дозвольте плагін (тільки Mac)
Плагін не з App Store, тому macOS може його заблокувати. Відкрийте **Термінал** і виконайте:
```
xattr -dr com.apple.quarantine ~/Documents/Resolume\ Arena/Extra\ Effects/WheelOfFortune.bundle
```
Якщо попередження все одно з'являється: **Системні параметри → Конфіденційність і безпека**, прокрутіть вниз
і натисніть **«Усе одно відкрити»**.

### ▶️ Крок 4 — Користуйтеся в Resolume
1. **Повністю закрийте Resolume й відкрийте знову** (плагіни завантажуються тільки під час запуску)
2. Відкрийте вкладку **Sources** → **Wheel of Fortune** і перетягніть його на клітинку кліпу
3. Впишіть імена в **Participants** (або завантажте `.txt` через **TXT Path**)
4. Натисніть **Spin** 🎉

### 🖼️ Фото
- **Photo Folder**: виберіть будь-яке фото в папці, і плагін візьме з неї всі `jpg`/`png`
- **List Source → Photos**: кожне фото стає учасником, ім'я береться з назви файлу (`Олена.jpg` → *Олена*)
- **List Source → Names**: імена беруться зі списку, а фото з такою самою назвою підтягуються автоматично
  (якщо *Photo Folder* не задано, фото шукаються в папці з `.txt`)

### 💡 Поради
- На **Spin** можна призначити клавішу або MIDI-кнопку: правий клік по параметру в Resolume
- **Remove Winner** вмикає режим без повторів: попередній переможець прибирається перед наступним запуском.
  **Reset** повертає всіх
- Якщо **Background** = 0, фон прозорий, і колесо можна накласти на будь-яке відео
- `.txt` зі списком треба зберігати в кодуванні **UTF-8**

### 🚀 Можливості
- 🎡 Режим **Wheel**: класичне колесо зі стрілкою, плашка переможця і його фото в центрі
- 🃏 Режим **Randomizer**: картка з променями, що обертаються. Імена й фото перебираються й сповільнюються,
  є кубок і список останніх переможців
- 🖼️ Фото учасників (фото з телефона показуються правильно, не боком)
- 🎊 Конфетті, плавне сповільнення, тривалість 2–20 с, 2–12 обертів
- 🎨 Палітри Classic / Luxury / Mono / Bright, зсув кольорів, лінії між секторами
- 📐 Розмір і положення на екрані, прозорий або чорний фон
- 🇺🇦 / 🇬🇧 мова написів на екрані

<details>
<summary>🎛️ Усі параметри</summary>

| Параметр | Що робить |
|---|---|
| Participants | імена через кому, крапку з комою або з нового рядка |
| TXT Path | список із `.txt` файлу (UTF-8) |
| Spin / Reset | запустити / повернути весь список і очистити історію |
| Show Winner, Winner Position | плашка переможця; внизу чи вгорі (для колеса) |
| Confetti | конфетті після вибору |
| Remove Winner | без повторів |
| Duration (s), Turns | 2–20 с, 2–12 обертів |
| Font Size, Wheel Size, Position X/Y | розмір тексту, розмір і положення |
| Palette, Hue Shift | кольори |
| Sector Border | лінії між секторами колеса |
| Background | прозорий (0) … чорний (1) |
| Language | Українська / English |
| Mode | Wheel / Randomizer |
| List Source, Photo Folder | звідки беруться учасники |
</details>

<details>
<summary>🛠️ Збирання з коду (для розробників)</summary>

Обидві платформи збираються з Linux або macOS. Як кросс-компілятор використовується [Zig](https://ziglang.org):
```
pip install ziglang
./scripts/build.sh
```
Скрипт завантажує [Resolume FFGL SDK](https://github.com/resolume/ffgl), GLEW і заголовки OpenGL від Khronos
і створює `build/WheelOfFortune-macOS.zip` та `build/WheelOfFortune-Windows.zip`.
`scripts/render_test.cpp` рендерить кадри без Resolume і без GPU. Сторонні компоненти: FFGL SDK, stb (public domain / MIT), GLEW.
</details>
