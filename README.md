# Тривога UA — карта повітряних тривог України

**Віджет для Windows, Linux та macOS.** Виберіть свій район або місто, щоб бачити його стан і отримувати сповіщення. На карті можна переглядати повітряні цілі, наближати окремі райони й переміщувати карту мишею.

**[Збірки для Windows та Linux](https://github.com/AdvaScript/ua-alert-widget/actions?query=workflow%3ADesktop+branch%3Adesktop%2Fwindows-linux+is%3Asuccess)** · [Інструкції та залежності](https://github.com/AdvaScript/ua-alert-widget/blob/desktop/windows-linux/Desktop/README.md) · [Завантажити для macOS](https://github.com/Khreptus/ua-alert-widget/releases/latest/download/UA-Alert.dmg)

Це форк [Khreptus/ua-alert-widget](https://github.com/Khreptus/ua-alert-widget). **Код для Windows та Linux розміщено в гілці [`desktop/windows-linux`](https://github.com/AdvaScript/ua-alert-widget/tree/desktop/windows-linux)**. У `main` залишається оригінальний застосунок для macOS.

![Віджет Qt із картою України, вибраним Києвом і демонстраційними позначками цілей](https://raw.githubusercontent.com/AdvaScript/ua-alert-widget/desktop/windows-linux/Desktop/preview.png)

*На зображенні вигадані дані.*

> [!WARNING]
> Віджет не замінює офіційні сповіщення та сирени. Дані можуть надходити із затримкою або бути неповними. Відсутність позначки на карті не підтверджує відбій.

## Встановлення для Windows та Linux

Увійдіть у GitHub, відкрийте [успішний запуск Desktop](https://github.com/AdvaScript/ua-alert-widget/actions/runs/51182504080) і прокрутіть до **Artifacts**. Якщо термін зберігання архівів минув, виберіть [новіший успішний запуск](https://github.com/AdvaScript/ua-alert-widget/actions?query=workflow%3ADesktop+branch%3Adesktop%2Fwindows-linux+is%3Asuccess) або зберіть проєкт із коду.

| Платформа | Архів | Як запустити |
|---|---|---|
| Windows 10 / 11 x64 | `ua-alert-windows-2022` | Розпакуйте весь архів і запустіть `ua-alert.exe`. Залиште DLL та вкладені папки поруч із програмою. |
| KDE Plasma 6 | `ua-alert-shells` | Встановіть `UA-Alert.plasmoid` за інструкцією нижче. |
| GNOME Shell 45–50 | `ua-alert-shells` | Виконайте `gnome-extensions install ./UA-Alert-gnome.zip`, повторно увійдіть у сеанс та ввімкніть **UA Alert** у Extensions. |
| Cinnamon | `ua-alert-shells` | Розпакуйте `UA-Alert-cinnamon.zip` у `~/.local/share/cinnamon/desklets/`. Виберіть **Desklets → Manage → UA Alert → +**. |
| Ubuntu 24.04 x64 | `ua-alert-ubuntu-24.04` | Встановіть [залежності Qt](https://github.com/AdvaScript/ua-alert-widget/blob/desktop/windows-linux/Desktop/README.md#встановлення) та виконайте `chmod +x bin/ua-alert && ./bin/ua-alert` у розпакованій папці. |
| Xfce | [Збірка з коду](https://github.com/AdvaScript/ua-alert-widget/blob/desktop/windows-linux/Desktop/README.md#віджети-linux) | Після встановлення модуля панелі виберіть **Panel → Add New Items → UA Alert**. Кнопка показує або закриває вікно Qt. |

### KDE Plasma 6, зокрема Arch Linux

Розпакуйте `ua-alert-shells`. У папці з файлом віджета виконайте

```sh
kpackagetool6 -t Plasma/Applet -i ./UA-Alert.plasmoid
```

Для оновлення замініть `-i` на `-u`. На робочому столі відкрийте **Edit Mode → Add or Manage Widgets**, знайдіть **UA Alert** і перетягніть його на стільницю. Вийдіть із режиму редагування.

Натисніть кнопку з повзунками або відкрийте **Configure UA Alert → Карта та сповіщення**. Виберіть область і район, увімкніть потрібні сповіщення та натисніть **Apply**. Київ і Севастополь доступні в групі **Міста**.

Віджети Plasma, GNOME та Cinnamon працюють самостійно. Щоб не бачити дві карти, закрийте окреме вікно Qt через **••• → Вийти**.

## Керування картою

| Дія | Керування |
|---|---|
| Вибрати район | Клацніть лівою кнопкою на карті. |
| Змінити масштаб від 1× до 12× | Прокрутіть колесо над потрібною точкою. |
| Перемістити карту | Затисніть колесо й перетягніть карту. |
| Скинути масштаб | Натисніть **1×** у віджеті оболонки або двічі натисніть колесо у Qt чи Plasma. |
| Відкрити параметри Qt | Натисніть ⚙ або **Ctrl+,**. Можна також запустити `ua-alert --settings`. |

У віджетах оболонок Linux сповіщення й звук початково вимкнені. Увімкніть їх у налаштуваннях потрібного віджета. Вікно Qt має окремі параметри автозапуску й розташування.

## Джерела даних у Windows та Linux

- **Тривоги** оновлюються приблизно кожні 6 секунд. Основне джерело — UkraineAlarm. Якщо запит не вдався, віджет послідовно перевіряє Dimap і RadarUA. Тривога в одній громаді може забарвити весь район.
- **Повітряні цілі** надходять із Dimap приблизно щосекунди. UkraineAlarm і Neptun доповнюють дані. Коли Dimap недоступний, відображаються лише збіги двох інших джерел. Позначки цілей не змінюють колір району.
- **«н/д»** означає, що даних про цілі бракує. Час у віджеті показує, коли отримано відповідь про тривоги.

## Збірка з коду

```sh
git clone --branch desktop/windows-linux --single-branch https://github.com/AdvaScript/ua-alert-widget.git
cd ua-alert-widget
```

[Посібник для Windows та Linux](https://github.com/AdvaScript/ua-alert-widget/blob/desktop/windows-linux/Desktop/README.md#збірка-з-кореня-репозиторію) містить залежності, команди CMake та тести. Щоб зібрати лише пакети для Plasma, GNOME та Cinnamon, встановіть Python 3 і `glib-compile-schemas`, а потім виконайте

```sh
python3 Desktop/shells/package.py build/shells
```

## macOS

Оригінальна версія [Khreptus/ua-alert-widget](https://github.com/Khreptus/ua-alert-widget) містить застосунок у рядку меню, сирену для обраного міста та віджети WidgetKit. Завантажте [UA-Alert.dmg](https://github.com/Khreptus/ua-alert-widget/releases/latest/download/UA-Alert.dmg), відкрийте образ і перетягніть **UA Alert** у «Програми». [Інструкції та випуски для macOS](https://github.com/Khreptus/ua-alert-widget/releases/latest) публікує автор оригіналу.
