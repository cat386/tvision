# Виджеты tvision и tvision-rs

Сравнение основано на публичных представлениях Rust в ревизии [1989250](https://github.com/cat386/tvision-rs/tree/198925017f36a8fdf7a33a362fd4da0e3efbd093/src/widgets) и C++ в ревизии `af3a429` до добавления этой галереи. Статус «есть» означает совпадение основного назначения. «Частичный аналог» означает, что существующий публичный класс C++ уже выполняет близкую пользовательскую задачу, но отличается поведением. Для статуса «отсутствует» в последней колонке указан новый класс и сценарий галереи.

| Публичный Rust API | Ближайший C++ API до правок | Статус | Различие или новый пример |
| --- | --- | --- | --- |
| `Background` | `TBackground` | Есть | Заполняет фон рабочего стола. |
| `Button` | `TButton` | Есть | Кнопка, команда, горячая клавиша и действие по умолчанию. |
| `Cluster`, `CheckBoxes`, `MultiCheckBoxes`, `RadioButtons` | `TCluster`, `TCheckBoxes`, `TMultiCheckBoxes`, `TRadioButtons` | Есть | Rust использует псевдонимы одного типа. C++ предоставляет отдельные классы. |
| `ColorSelector`, `ColorDisplay`, `ColorDialog` | `TColorSelector`, `TColorDisplay`, `TColorDialog` | Есть | Выбор и предпросмотр атрибутов палитры. |
| `Color256Selector`, `Color256Dialog` | `TColorSelector`, `TColorDialog` | Частичный аналог | Диалог C++ редактирует базовую BIOS-палитру. Rust предоставляет отдельный выбор из 256 цветов. |
| `Combo`, `ComboWindow` | `THistory`, `THistoryWindow` | Частичный аналог | C++ показывает историю поля. Rust позволяет приложению передать фиксированный список и ограничить им ввод. |
| `Desktop`, `Dialog`, `Group`, `Window`, `Frame` | `TDeskTop`, `TDialog`, `TGroup`, `TWindow`, `TFrame` | Есть | Рабочий стол, модальность, владение дочерними представлениями и рамки. |
| `Editor`, `FileEditor`, `Memo`, `EditWindow`, `Indicator` | `TEditor`, `TFileEditor`, `TMemo`, `TEditWindow`, `TIndicator` | Частичный аналог | C++ покрывает редактирование, файловый ввод-вывод и индикатор позиции. Rust добавляет API подсветки синтаксиса и диагностики. |
| `ChDirDialog`, `DirListBox`, `FileDialog`, `FileInfoPane`, `FileList` | `TChDirDialog`, `TDirListBox`, `TFileDialog`, `TFileInfoPane`, `TFileList` | Есть | Выбор файлов и каталогов и предпросмотр метаданных. |
| `DriveDialog` | `TChDirDialog` | Частичный аналог | Выбор диска в C++ входит в навигацию по каталогам. Rust выделяет его в самостоятельный диалог. |
| `FilePanel`, `DualPanel` | `TFileList`, `TDirListBox`, `TGroup` | Частичный аналог | C++ даёт списки файлов и каталогов внутри диалога. Rust добавляет панели файлового менеджера, сортировку, фильтры и координацию двух панелей. |
| `HelpViewer`, `HelpWindow` | `THelpViewer`, `THelpWindow` | Есть | Справочные темы, ссылки и окно просмотра. |
| `History`, `HistoryWindow` | `THistory`, `THistoryWindow` | Есть | Повторное использование введённых ранее значений. |
| `InputLine` | `TInputLine` | Частичный аналог | Есть редактирование, выделение, буфер обмена и валидация. Rust дополнительно предоставляет API автодополнения. |
| `ListBox` | `TListBox`, `TListViewer` | Есть | Выбор в прокручиваемом списке. |
| `MenuBar`, `MenuSession` | `TMenuBar`, `TMenuView`, `TMenuBox`, `TMenuPopup` | Есть | C++ хранит состояние активного меню в представлениях. |
| `MonoColorSelector`, `MonoColorDialog` | `TMonoSelector`, `TColorDialog` | Частичный аналог | Выбор монохромного атрибута в C++ встроен в общий диалог цвета. Rust предоставляет отдельный диалог. |
| `message_box`, `message_box_rect`, `input_box` | `messageBox`, `messageBoxRect`, `inputBox` | Есть | Модальные сообщения и запрос текста. Это функции сборки диалога. |
| `Outline` | `TOutline`, `TOutlineViewer` | Есть | Иерархический список со сворачиванием ветвей. |
| `TreeView` | `TOutline`, `TOutlineViewer` | Частичный аналог | C++ поддерживает раскрытие и навигацию по дереву. Rust добавляет флажки с тремя состояниями и отложенную загрузку узлов. |
| `TreeTable` | `TOutlineViewer` | Частичный аналог | C++ выводит иерархические строки. Rust связывает дерево с колонками, сортировкой и табличной моделью. |
| `LogView` | `TTerminal` | Частичный аналог | C++ выводит прокручиваемый текстовый поток. Rust оперирует записями с уровнями и метаданными. |
| `ScrollBar`, `Scroller`, `Terminal` | `TScrollBar`, `TScroller`, `TTerminal` | Есть | Прокрутка и вывод текста в буфер терминала. |
| `StaticText`, `Label` | `TStaticText`, `TLabel` | Есть | Статический текст и подпись элемента диалога. |
| `StatusLine` | `TStatusLine` | Есть | Контекстные команды и горячие клавиши. |
| `FilterValidator`, `RangeValidator`, `PictureValidator`, `StringLookupValidator`, `FnValidator` | `TFilterValidator`, `TRangeValidator`, `TPXPictureValidator`, `TStringLookupValidator`, `TValidator` | Частичный аналог | Стандартные валидаторы соответствуют друг другу. Для функции-предиката C++ использует подкласс `TValidator`. Это компоненты поля ввода. |
| `mvc::ModelWindow` | `TWindow` | Частичный аналог | C++ даёт окно и обработку событий. Rust связывает окно с моделью и контроллером. |
| `ProgressBar`, `Gauge`, `Spinner` | — | Отсутствует | `TProgressBar`, `TGauge`, `TSpinner` · `controls`. Ползунок обновляет заполнение и пороги. Кнопка на панели останавливает и возобновляет индикатор. |
| `Slider`, `Rating`, `SpinBox` | — | Отсутствует | `TSlider`, `TRating`, `TSpinBox` · `controls`. Мышь или стрелки меняют значение. В `TSpinBox` работают стрелки вверх и вниз и прямой ввод. |
| `InputLong` | — | Отсутствует | `TInputLong` · `controls`. В поле Signed input можно ввести отрицательное или положительное целое число в заданном диапазоне. |
| `TimePicker`, `DurationEdit` | — | Отсутствует | `TTimePicker`, `TDurationEdit` · `wizard`, страница Schedule. Введи время и длительность, затем нажми Next. |
| `Calendar`, `CalendarPopup`, `DatePicker` | `TCalendarView` только в примере `tvdemo` | Отсутствует в публичном API | `TCalendar`, `TCalendarPopup`, `TDatePicker` · `calendar`. Стрелки и PgUp/PgDn меняют дату. Alt+Down открывает окно выбора. |
| `Breadcrumbs`, `Toolbar` | — | Отсутствует | `TBreadcrumbs`, `TToolbar` · `controls`. Выбери сегмент пути или выполни команду с панели. |
| `ColoredText`, `Line` | — | Отсутствует | `TColoredText`, `TLine` · `controls`. Цветная инструкция и двойной разделитель. |
| `Sparkline`, `BarChart` | — | Отсутствует | `TSparkline`, `TBarChart` · `controls`. Отображение ряда измерений и подписанных значений. |
| `TabView`, `Splitter` | — | Отсутствует | `TTabView`, `TSplitter` · `layout`. Клик или Ctrl+PgUp/Ctrl+PgDn переключает страницы. Перетащи разделитель на странице Split pane. |
| `Wizard`, `WizardDialog` | — | Отсутствует | `TWizard`, `TWizardDialog` · `wizard`. Back и Next переключают шаги, Next проверяет текущую страницу. |
| `Table` | — | Отсутствует | `TDataTable` · `data`, страница Table. Прокрутка, заголовки колонок и выбор строки. |
| `PropertyGrid` | — | Отсутствует | `TPropertyGrid` · `data`, страница Properties. F2 открывает текстовое поле. Пробел переключает булевы значения и варианты перечисления. |
| `HexView` | — | Отсутствует | `THexView` · `data`, страница Hex dump. Просмотр смещений, шестнадцатеричных байтов и ASCII; C++-вариант предназначен для чтения. |
| `DiffView` | — | Отсутствует | `TDiffView` · `data`, страница Diff. Сопоставляет строки с выделением добавлений и удалений. Для больших входов используется позиционное сравнение. |
| `MarkdownViewer` | — | Отсутствует | `TMarkdownViewer` · `data`, страница Markdown. Перенос текста и базовое оформление заголовков, списков, цитат и блоков кода. |
| `CommandPalette` | — | Отсутствует | `TCommandPalette` · `palette`. Набери часть команды, выбери стрелками и нажми Enter. Список команд передаёт приложение. |
| `Toast`, `Tooltip` | — | Отсутствует | `TToast`, `TTooltip` · `controls`. Notify показывает временное сообщение. Наведение на уровень запускает таймер подсказки. |
| `InteractiveTerminal` | — | Отсутствует | `TInteractiveTerminal` · `terminal`. Введи `echo Hello` в дочерней оболочке. На Windows используется ConPTY, на Unix — PTY. Эмуляция включает UTF-8, базовое позиционирование, стили и очистку экрана. |

В таблицу входят также основные публичные фабрики диалогов и типы, влияющие на поведение виджетов. Модели таблиц, записи, палитры, идентификаторы, флаги и функции разбора входят в состав API соответствующих виджетов.

## Реализации

- Индикаторы, ползунок, рейтинг, графики, панель команд, навигационная цепочка и уведомления. [widgets.cpp](../../source/tvision/widgets.cpp)
- Числовые поля, время, длительность и поля со стрелками. [widgetfields.cpp](../../source/tvision/widgetfields.cpp)
- Вкладки, разделитель и мастер. [widgetlayout.cpp](../../source/tvision/widgetlayout.cpp)
- Календарь, окно выбора и поле даты. [widgetcalendar.cpp](../../source/tvision/widgetcalendar.cpp)
- Таблица, редактор свойств, палитра команд и просмотр данных. [widgetdata.cpp](../../source/tvision/widgetdata.cpp)
- Терминальное представление и подключение дочерней оболочки. [widgetterminal.cpp](../../source/tvision/widgetterminal.cpp) · [widgetpty.cpp](../../source/platform/widgetpty.cpp)

## Сборка и запуск

Новые классы объявлены в [widgets.h](../../include/tvision/widgets.h). Галерея собрана из [tvwidgets.cpp](tvwidgets.cpp). Вызов без аргументов открывает меню Widgets. Аргумент сразу открывает выбранный сценарий. Для галереи нужен терминал размером от 70×23. Esc закрывает диалог, Alt+X завершает программу.

```sh
cmake -S . -B build -DTV_BUILD_EXAMPLES=ON
cmake --build build --config Release --target tvwidgets
./build/tvwidgets controls
./build/tvwidgets layout
./build/tvwidgets data
./build/tvwidgets wizard
./build/tvwidgets calendar
./build/tvwidgets palette
./build/tvwidgets terminal
```

В одноконфигурационной сборке Windows используй `.\build\tvwidgets.exe <сценарий>`. При сборке Visual Studio путь имеет вид `.\build\Release\tvwidgets.exe <сценарий>`.

## Проверки

| Конфигурация | Результат |
| --- | --- |
| Ubuntu WSL, GCC, Release, C++14 | Библиотека и примеры собраны. Прошли все 114 тестов. |
| Ubuntu WSL, галерея в псевдотерминале | Проверены запуск всех семи режимов, изменение значения, переключение страниц, всплывающий календарь, поиск команды и обмен с дочерней оболочкой. |
| Windows, MinGW/GCC, Release | Библиотека и примеры собраны. Прошли 104 из 105 тестов, включая шесть новых. `Far2l.ShouldReadFar2lInput` также падает на исходной ревизии `af3a429`. |
| Windows, MinGW/GCC, Release, C++14, без unity и PCH | Библиотека и все примеры собраны. |
| Windows ConPTY | Локальная проверка получила приглашение `cmd.exe`, отправила команду и прочитала её результат. |
