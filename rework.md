# Rework Plan: vrwork + CUBE-2

## Current situation

- `vrwork` is the stable VR baseline and reference for expected headset behavior.
- `CUBE-2` already contains the new classroom features from your teammate: room creation, join-by-code flow, virtual keyboard, VOIP bootstrap, lecture screens, and overhead moderation panels.
- The current technical merge strategy is conservative: keep `CUBE-2` as the functional base for multiplayer/classroom logic, and restore reliable VR behavior instead of trying to rebuild the whole project architecture from `vrwork`.

## Main technical risks

- VR is being replaced too early by desktop fallback logic.
- LAN discovery through `OnlineSubsystemNull` can be inconsistent between different editor machines.
- Testing from ordinary PIE / VR Preview across different computers is not a reliable target scenario.
- VOIP currently depends on local audio capture availability and can fail silently on some machines.

## Current implementation status

- `CUBE-2` is now the active technical base.
- `vrwork` remains a reference project for VR behavior, input expectations, and test comparison.
- The conservative merge path is not a literal file-by-file transplant from `vrwork`.
- Instead, the classroom and networking logic stays in `CUBE-2`, while VR reliability is restored inside `KemSUinVR`.
- Full project compilation works when the correct project target is used.
- Both the editor target and the regular Windows game target compile successfully on UE 5.7.

## Build notes

- Build the project with the target `KUB_KiberUniversitetBudushegoEditor`.
- Do not use the generic `UnrealEditor` target for this project-level validation.
- Using `UnrealEditor` in this workspace can create a false duplicate action conflict for `NodeToCode`.

Working build command:

`Build.bat KUB_KiberUniversitetBudushegoEditor Win64 Development -Project="C:\Users\stud\Desktop\VR Codex Experemental\CUBE-2\KUB_KiberUniversitetBudushego.uproject" -NoHotReloadFromIDE -Progress`

Working game build command:

`Build.bat KUB_KiberUniversitetBudushego Win64 Development -Project="C:\Users\stud\Desktop\VR Codex Experemental\CUBE-2\KUB_KiberUniversitetBudushego.uproject" -NoHotReloadFromIDE -Progress`

## What has already been stabilized

- desktop fallback no longer triggers immediately before XR has a chance to initialize;
- local control mode detection now checks XR/HMD readiness more conservatively;
- LAN room creation and discovery in `OnlineSubsystemNull` now use safer settings for Null sessions;
- LAN logging is expanded, so host / search / join behavior is easier to diagnose;
- the project and plugin compile cleanly on UE 5.7 with the current codebase.

## What you need to do as the designer

### 1. Prepare interface mockups

You should prepare clean mockups for:

- the lobby hub panel;
- auditorium selection cards;
- join-by-code panel;
- virtual keyboard;
- room code plate;
- browser / lecture control desk;
- overhead moderation mini-panel above another student's head;
- cursor redesign;
- keyboard redesign.

For each mockup, it is useful to define:

- desktop version;
- VR version;
- states: idle, hover, pressed, disabled;
- target size in world space;
- color palette;
- typography;
- icon set;
- spacing rules.

### 2. Define spatial layout rules

You need to make a small layout spec for world-space UI:

- height of each plate relative to the player;
- minimum comfortable reading distance in VR;
- angle of the panels relative to the user;
- safe position for the overhead panel above the player's head;
- placement of shared screen, local screen clone, and teacher console;
- placement of keyboard and cursor interaction zones.

Important note:
the overhead menu is currently too high, so this spec should explicitly define the acceptable vertical offset.

### 3. Make a dedicated UI showroom level

You need a separate level containing:

- all plate variants;
- keyboard variants;
- cursor variants;
- overhead menu variants;
- comparison layouts for VR and desktop.

This will speed up iteration and let us validate readability without touching the classroom level every time.

### 4. Prepare art/design tasks for the environment

You should create or commission:

- central lobby blockout and final model;
- visual style for auditorium plates;
- head variants for students;
- head selection UI concept;
- visual concept for the large lecture screen duplication system;
- visual concept for the 3D object spawning interface.

## Technical testing rules

- For LAN tests between different computers, use `Standalone Game` or `Launch Game` from the editor.
- Do not use ordinary PIE / in-editor VR Preview as the main cross-machine networking test mode.
- All machines should have the same project content and preferably the same UE 5.7 build.
- Open the firewall for Unreal Editor / standalone game traffic if Windows blocks the session.
- For VR tests, make sure an OpenXR runtime is installed and active on the VR machine.

## Suggested manual test scenario

1. Host machine:
   run the project as `Standalone Game`, create an auditorium, note the room code.
2. Client machine A:
   run the same project as `Standalone Game`, join by room code.
3. Client machine B:
   run the same project as `Standalone Game`, join by room code.
4. Verify:
   both clients reach the same auditorium, both can see the shared classroom state, voice initializes, and VR does not fall back to desktop on the headset machine.

## If LAN is still flaky after the current fixes

The next conservative improvement I would recommend is:

- add a direct IP join fallback in addition to room-code discovery.

That would give you a reliable debugging path even when LAN broadcast discovery behaves differently on office and home networks.

---

# План доработки: vrwork + CUBE-2

## Текущая ситуация

- `vrwork` является стабильной VR-базой и референсом по ожидаемому поведению шлема.
- В `CUBE-2` уже есть новые функции, которые добавил твой напарник: создание комнат, вход по коду, виртуальная клавиатура, базовая интеграция VOIP, лекционные экраны и панели управления над головой.
- Текущая стратегия объединения максимально консервативная: оставить `CUBE-2` основной базой для логики мультиплеера и аудиторий, а стабильную работу VR восстановить без попытки пересобрать всю архитектуру проекта заново на основе `vrwork`.

## Основные технические риски

- VR слишком рано заменяется desktop fallback-логикой.
- Обнаружение LAN-сессий через `OnlineSubsystemNull` может вести себя нестабильно на разных машинах с редактором.
- Тестирование через обычный PIE или `VR Preview` на разных компьютерах не является надежным сценарием проверки сети.
- VOIP сейчас зависит от наличия локального устройства захвата звука и на некоторых машинах может ломаться без явной ошибки.

## Текущий статус реализации

- `CUBE-2` сейчас является основной технической базой.
- `vrwork` остается референсным проектом для проверки VR-поведения, ожиданий по input и сравнительного тестирования.
- Консервативный путь слияния не подразумевает буквальный перенос файлов из `vrwork` в `CUBE-2`.
- Вместо этого логика аудиторий и сети остается в `CUBE-2`, а надежность VR восстанавливается внутри `KemSUinVR`.
- Полная сборка проекта работает при использовании правильного project target.
- И editor target, и обычный Windows game target успешно собираются на UE 5.7.

## Заметки по сборке

- Собирать проект нужно через target `KUB_KiberUniversitetBudushegoEditor`.
- Не стоит использовать generic target `UnrealEditor` для проверки именно этого проекта.
- Использование `UnrealEditor` в этом workspace может вызывать ложный duplicate action conflict для `NodeToCode`.

Рабочая команда сборки редактора:

`Build.bat KUB_KiberUniversitetBudushegoEditor Win64 Development -Project="C:\Users\stud\Desktop\VR Codex Experemental\CUBE-2\KUB_KiberUniversitetBudushego.uproject" -NoHotReloadFromIDE -Progress`

Рабочая команда сборки игры:

`Build.bat KUB_KiberUniversitetBudushego Win64 Development -Project="C:\Users\stud\Desktop\VR Codex Experemental\CUBE-2\KUB_KiberUniversitetBudushego.uproject" -NoHotReloadFromIDE -Progress`

## Что уже удалось стабилизировать

- desktop fallback больше не срабатывает мгновенно до того, как XR успевает инициализироваться;
- определение локального режима управления теперь более аккуратно проверяет готовность XR/HMD;
- создание и поиск LAN-комнат в `OnlineSubsystemNull` теперь используют более безопасные настройки для Null sessions;
- сетевые логи по LAN расширены, поэтому поведение host / search / join теперь проще диагностировать;
- проект и плагин чисто компилируются на UE 5.7 в текущем состоянии кодовой базы.

## Что тебе нужно сделать как дизайнеру

### 1. Подготовить макеты интерфейсов

Тебе нужно подготовить аккуратные макеты для:

- панели центрального лобби;
- карточек выбора аудиторий;
- панели входа по коду;
- виртуальной клавиатуры;
- плашки с кодом комнаты;
- панели браузера / управления лекцией;
- мини-панели модерации над головой другого студента;
- нового курсора;
- новой клавиатуры.

Для каждого макета полезно определить:

- desktop-версию;
- VR-версию;
- состояния: idle, hover, pressed, disabled;
- целевой размер в world space;
- цветовую палитру;
- типографику;
- набор иконок;
- правила отступов.

### 2. Определить правила пространственного расположения

Тебе нужно сделать небольшой layout spec для world-space UI:

- высота каждой плашки относительно игрока;
- минимальная комфортная дистанция чтения в VR;
- угол панелей относительно пользователя;
- безопасное положение панели над головой игрока;
- расположение общего экрана, локального дубля экрана и консоли преподавателя;
- расположение зон взаимодействия с клавиатурой и курсором.

Важное замечание:
сейчас меню над головой находится слишком высоко, поэтому в этом спецификационном документе нужно явно зафиксировать допустимый вертикальный оффсет.

### 3. Сделать отдельный уровень-витрину для UI

Тебе нужен отдельный уровень, в котором будут:

- все варианты плашек;
- варианты клавиатуры;
- варианты курсора;
- варианты меню над головой;
- сравнительные раскладки для VR и desktop.

Это ускорит итерации и позволит проверять читаемость интерфейса без постоянного вмешательства в уровень аудитории.

### 4. Подготовить художественные и дизайн-задачи по окружению

Тебе нужно создать самостоятельно или отдать в работу:

- blockout и финальную модель центрального лобби;
- визуальный стиль для плашек аудиторий;
- варианты голов для студентов;
- концепт UI выбора головы;
- визуальную концепцию дублирования большого лекционного экрана;
- визуальную концепцию интерфейса добавления 3D-объектов.

## Технические правила тестирования

- Для LAN-тестов между разными компьютерами используй `Standalone Game` или `Launch Game` из редактора.
- Не используй обычный PIE или встроенный `VR Preview` как основной режим проверки межмашинной сети.
- На всех машинах должен быть одинаковый контент проекта и желательно одна и та же сборка UE 5.7.
- Если Windows блокирует соединение, открой доступ в firewall для Unreal Editor / standalone game.
- Для VR-тестов убедись, что на VR-машине установлен и активен OpenXR runtime.

## Рекомендуемый ручной сценарий тестирования

1. Машина хоста:
   запустить проект как `Standalone Game`, создать аудиторию и записать код комнаты.
2. Клиентская машина A:
   запустить тот же проект как `Standalone Game` и войти по коду комнаты.
3. Клиентская машина B:
   запустить тот же проект как `Standalone Game` и войти по коду комнаты.
4. Проверить:
   оба клиента должны попасть в одну аудиторию, видеть одно и то же состояние класса, VOIP должен инициализироваться, а VR на машине со шлемом не должен падать в desktop-режим.

## Если LAN останется нестабильным после текущих правок

Следующее консервативное улучшение, которое я бы рекомендовал:

- добавить fallback-подключение по прямому IP в дополнение к входу по коду комнаты.

Это даст надежный путь для отладки даже в тех случаях, когда LAN-broadcast discovery ведет себя по-разному в офисной и домашней сети.
