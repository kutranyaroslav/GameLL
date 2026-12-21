# Диагностика и результаты GameLL

[Устройство рендера](LightingArchitecture.md) · [Алгоритм теней](ShadowArchitecture.md) · [Миграция](LightingMigration.md)

## Результат проверки

Проверялась рабочая копия с локальными изменениями пользователя. Эталон снят до замены освещения. Измерения относятся к сборкам CMake + Ninja, C++17.

| Платформа | Конфигурация | Проверка |
|---|---|---|
| macOS arm64, AppleClang 14.0.3, SFML 2.6.2 | Release и RelWithDebInfo, GAMELL_PROFILE=OFF | Собраны GameLLCore, GameLL и GameLLLightingBench. Запуск DEMO до и после, замеры CPU и времени кадра |
| Та же машина | RelWithDebInfo, GAMELL_PROFILE=ON | Tracy 0.15.0 собран, игра запустилась и завершила сценарий DEMO |
| Windows 11 в Parallels, x64, MSVC 19.52, SFML 2.6.1 static | RelWithDebInfo, GAMELL_PROFILE=ON | Собраны игра, два набора тестов и бенчмарк. 121 кадр DEMO, штатное завершение. Без подключённого клиента Tracy |

На macOS Release и Windows RelWithDebInfo прошли **106/106** модульных и **47/50** интеграционных тестов. Все 13 новых тестов Lighting и 6 ShadowLayers прошли на обеих платформах. Включены пиксельные проверки шейдера и программной ветви, масштаб и поворот камеры, край конуса, перекрытие ног фасадом стола, перенос между слоями 3 и 4, сообщения об открытии и закрытии двери, перемещение и удаление препятствия.

Три ошибки Content при локальных ресурсах воспроизводились на исходной версии macOS. ResourceTablesPointAtExistingFiles, MapsReferenceExistingEntitiesAndMaps и EntitiesReferenceExistingSheetsAndSounds обнаруживают уже существующие файлы из known_missing.txt. В отдельной копии с ресурсами из Git 069ca6f у исходного и нового движка ошибаются ResourceTablesPointAtExistingFiles, MapsReferenceExistingEntitiesAndMaps и WeaponsUseRealItems. Состав локальных и отслеживаемых ресурсов различается. Список исключений не менялся. Проверка VisualStudioProjectListsEverySource пропускает только файлы ._ с сигнатурой метаданных AppleDouble, настоящие .h и .cpp по-прежнему проверяются.

## Сравнение DEMO

[Все шесть пар запусков](lighting-demo.csv). Одна машина, macOS, профиль отключён, та же DEMO, неподвижный игрок, один и тот же стартовый вид, 10 видимых источников, сцена и lightmap 576×325. Обычные bloom, постобработка и фонарик включены. Встроенный `--smoke "game:361"` отключает VSync, лимит FPS и сохранение. Первые 31 кадр исключены, остаётся 330 игровых кадров без меню. Средний FPS рассчитан как 1000 / среднее время кадра в мс. 1% low — 1000 / среднее четырёх самых длинных кадров. P95 и P99 здесь взяты по рангу с округлением вверх. Память — максимальный RSS процесса по macOS time -l за весь запуск.

Основное сравнение ниже включает все пары с одинаковым размером окна 1728×977. У пар A и C различались два пикселя высоты окна на macOS. Они оставлены в CSV, чтобы показать разброс. В самых ранних пробных запусках под переменной нагрузкой времена кадра составляли десятки миллисекунд, поэтому здесь приведены последовательные повторные замеры обеих версий с одинаковыми счётчиками.

| Сборка и пара | Версия | Кадр, мс | P50 | P95 | P99 | FPS | 1% low | DrawLighting, мс | Видимость, мс | RSS, МиБ |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Release D | До | 1.651 | 0.913 | 3.459 | 4.067 | 605.7 | 188.8 | 0.38922 | 0.19250 | 492.6 |
| Release D | После | 1.738 | 1.050 | 4.367 | 5.866 | 575.3 | 145.9 | 0.03935 | 0.00341 | 489.9 |
| RelWithDebInfo B | До | 1.994 | 1.324 | 4.557 | 6.771 | 501.4 | 91.2 | 0.40753 | 0.21884 | 484.2 |
| RelWithDebInfo B | После | 2.021 | 1.762 | 5.146 | 6.619 | 494.9 | 143.1 | 0.03560 | 0.00342 | 474.5 |
| RelWithDebInfo E | До | 1.591 | 0.926 | 3.347 | 3.920 | 628.6 | 164.3 | 0.41363 | 0.22023 | 493.4 |
| RelWithDebInfo E | После | 1.279 | 0.701 | 3.031 | 3.852 | 781.7 | 208.8 | 0.03330 | 0.00321 | 496.7 |
| RelWithDebInfo F | До | 1.385 | 0.818 | 2.905 | 3.650 | 722.2 | 231.1 | 0.39827 | 0.21470 | 493.3 |
| RelWithDebInfo F | После | 1.152 | 0.706 | 2.723 | 3.623 | 867.8 | 213.4 | 0.02786 | 0.00248 | 492.8 |

В паре D CPU-время вызова DrawLighting снизилось примерно в 9,9 раза. Средний полный кадр в той же паре стал длиннее на 0,087 мс. В RelWithDebInfo средний кадр улучшился в двух парах из трёх. Скорость вывода кадров зависит и от драйвера, системной нагрузки и постобработки. Ускорение вычислений света воспроизводится устойчивее, чем выигрыш полного кадра. Снимки стартового вида показали близкую экспозицию, рисунок на углах и у стен немного отличается. Сравнение по одному ракурсу не доказывает одинаковую картинку на всех картах.

| На один игровой кадр DEMO после прогрева | До | После |
|---|---:|---:|
| Вызовы TraceTiles для освещения | 1005 | 0 |
| Вызовы SolidTileBounds для освещения | 6601 | 0 |
| Вершины, отправленные с учётом повторного рисования | 50232 | 2841 |
| Отправки геометрии света | 20 | 2 |
| Повторное использование геометрии | Кеша нет | 9 из 10 |
| Проходы GLSL для самих ламп | 0, прежний фиксированный конвейер | 2 пакета, круг и конус |
| Отдельный проход GPU для теней | Нет | Нет |

Таймеры steady_clock и дополнительные счётчики для сравнения стояли в двух изолированных копиях. В игре их временного вывода нет. Время DrawLighting включает подготовку и отправку команд с завершением lightmap, без последующего умножения на сцену. Видимость измерялась вокруг старого LightOutline и суммарно вокруг новых BuildMesh. Границы разные, новая функция ещё и формирует треугольники. Для обоих вариантов измерено время на стороне CPU. Фактическое время GPU не измерялось. В старом пути запросы к тайлам учитывают и проверку клетки самой лампы. Нулевые значения в новой версии относятся к баллистическому обходу тайлов. Тесты сторон в угловых секторах продолжают выполняться.

В Windows с включённым профилированием отдельный контрольный запуск DEMO дал 16,191 мс в среднем за 120 кадров, медиану 6,751 мс, P95 88,922 мс, P99 116,124 мс и максимум 218,395 мс. Это короткий запуск с прогревом в виртуальной машине. Стабильные 60 или 120 FPS не подтверждены. Причина длинных кадров за пределами изолированного теста CPU требует отдельного захвата. Данных для сравнения исходного и нового GPU-времени в Windows нет.

## Масштабирование

[Release macOS](lighting-release.csv) · [RelWithDebInfo macOS](lighting-relwithdebinfo.csv) · [RelWithDebInfo MSVC](lighting-msvc.csv)

Бенчмарк запускает 20 кадров прогрева и 240 измеряемых кадров на каждую комбинацию. Считаются замена динамического снимка, Build и подтверждение изменений. Ввод, извлечение из ECS, начальная индексация статической карты, графический драйвер, постобработка и display в этот тест не входят. Для процентилей бенчмарк использует индекс floor((N−1)·p). В CSV есть размеры кеша, вершины, сектора, число пакетов и видимых источников.

Среднее время CPU в мс на Windows с Tracy ON без подключения зрителя.

| Сцена | 1 | 10 | 25 | 50 | 100 | 200 |
|---|---:|---:|---:|---:|---:|---:|
| static | 0.0015 | 0.0139 | 0.0305 | 0.0641 | 0.1442 | 0.2445 |
| dynamic | 0.0050 | 0.3416 | 0.5472 | 1.2515 | 2.3437 | 7.3341 |
| mixed | 0.0064 | 0.0716 | 0.1828 | 0.4464 | 0.8508 | 1.8768 |
| large | 0.0005 | 0.0020 | 0.0068 | 0.0149 | 0.0283 | 0.0636 |
| dense | 0.0096 | 0.2790 | 0.8046 | 1.8601 | 2.8270 | 4.7329 |
| transient | 0.0042 | 0.1374 | 0.3170 | 0.6648 | 1.7578 | 2.9321 |

Камера 960×540. В static меняется только интенсивность. В dynamic все источники движутся, каждый седьмой имеет вращающийся конус. В mixed чередуются статические, движущиеся и временные источники, дверь открывается или закрывается раз в шесть кадров. В каждой сцене есть составной полупрозрачный стол. В large размещены 8817 статических форм после объединения, из 200 источников видны 40. В dense в области теста 119 статических форм вместо 51 и движутся все источники. В transient кеширование отключено ключом 0. Многослойность и реальный Message Bus проверяются отдельно в ShadowLayers.

Для смешанного сценария на Windows с 50 источниками среднее 0,446 мс, P95 0,934 мс. С 200 — среднее 1,877 мс, P95 3,453 мс. При 200 движущихся лампах среднее достигло 7,334 мс, P95 18,903 мс. В плотной сцене с 200 лампами среднее 4,733 мс, P95 6,160 мс. Результат отдельного прогона зависит от нагрузки виртуальной машины. На macOS Release у 200 движущихся источников среднее 1,403 мс, у плотной сцены 2,870 мс. Пока сохранён однопоточный расчёт. В первую очередь стоит проверить пики активных секторов, изменения позиций и ожидание display на реальном оборудовании.

## Как повторить

Откройте Developer PowerShell для x64 либо терминал CLion с настроенным окружением MSVC. Начальная папка — внутренняя GameLL с CMakeLists.txt, Assets и src. В Windows на проверенной машине использовались инструменты CLion. При другой установке исправьте путь к ним. Используется уже загруженный GoogleTest из текущего каталога сборки CLion.

```powershell
$tools = "$env:LOCALAPPDATA\Programs\CLion 2026.2.2\bin"
$cmake = "$tools\cmake\win\aarch64\bin\cmake.exe"
$ctest = "$tools\cmake\win\aarch64\bin\ctest.exe"
$ninja = "$tools\ninja\win\aarch64\ninja.exe"
$gtest = "$PWD\cmake-build-debug-ninja\_deps\googletest-src"
$build = "build-light-tracy"
& $cmake -S . -B $build -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" -DCMAKE_BUILD_TYPE=RelWithDebInfo -DGAMELL_PROFILE=ON -DGAMELL_BUILD_TESTS=ON "-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=$gtest"
& $cmake --build $build --parallel 3 --target GameLL GameLLUnitTests GameLLIntegrationTests GameLLLightingBench
& $ctest --test-dir $build -R 'Lighting\.|ShadowLayers\.' --output-on-failure
& $ctest --test-dir $build --output-on-failure
& ".\$build\GameLLLightingBench.exe" 240
& ".\$build\GameLL.exe" --map DEMO --smoke "game:361"
```

Для чистого замера повторите конфигурацию с другим каталогом, `-DGAMELL_PROFILE=OFF` и Release либо RelWithDebInfo. Если локальной копии GoogleTest нет, уберите аргумент FETCHCONTENT_SOURCE_DIR_GOOGLETEST и позвольте CMake получить закреплённую версию. В macOS используйте обычные cmake и ctest, Ninja и `-DCMAKE_PREFIX_PATH=/opt/homebrew/opt/sfml@2`, без аргумента CMAKE_MAKE_PROGRAM и без расширения .exe. Встроенный smoke выводит агрегаты игрового кадра без первого кадра. Для детального анализа используйте Tracy.

1. В CLion выберите RelWithDebInfo, `GAMELL_PROFILE=ON`, цель GameLL, аргументы `--map DEMO` и рабочий каталог внутренней GameLL. Запустите без отладчика. Подключите Tracy 0.15.0 к localhost. Клиент собран в режиме TRACY_ON_DEMAND.
2. Сравните последовательно неподвижную сцену, движение камеры, вращение фонарика, выстрелы и открытие двери на карте с дверью. По 10 секунд на участок. Для измерения выключите режимы F7. Выделите игровые кадры после загрузки.
3. Откройте Lighting / Total и сопоставьте Cache Misses, Rebuilt Lights, Dirty Chunks, Segments и Sector Tests. При смене цвета у неподвижной лампы сохраняется попадание в кеш. Когда дверь открывается, проверяйте только чанки в пределах лампы. Сверьте кадры с Window / display и загрузкой ресурсов.
4. На Windows GPU-зоны появляются только при подключённом Tracy, доступных функциях GL_ARB_timer_query, положительной точности счётчика и подходящем активном контексте SFML. Встроенный Tracy отключает OpenGL-таймеры на Apple. Отсутствие дорожки GPU означает отсутствие измерения. Время sf::RenderTarget::draw на CPU не заменяет GPU timestamp.

## Справочник Tracy

Перечислены названия после соответствующего префикса. Зоны рисования включают передачу вершин через SFML. Отдельных рабочих потоков и отдельного прохода теней нет, поэтому для них не создаются фиктивные зоны.

| Префикс зон | Этапы |
|---|---|
| Lighting / | Total, Collect Lights, Transient Lights, Occlusion Update, Update, Culling, Cache Lookup, Cache Invalidation, Cache Rebuild, Visibility Polygon, Occlusion Query, Sort Angles, Mesh Generation, Batch Generation, Lightmap, Draw Calls, Composite, Debug overlay |
| Shadows / | Geometry Build, Collect Occluders, Static Occluders, Dynamic Occluders, Geometry Merge, Spatial Query, Cache Lookup, Mask Generation |
| Shaders / | Compile, Uniform Updates, Lighting Pass, Bloom Pass, Composite Pass |
| GPU / | Lightmap, Lighting Pass, Lightmap multiply, Bloom, Composite |
| Связанные участки | S_Lighting::DrawFlashlight, Map / Diagnostic tile outlines, OpenBone / Create skeleton, Animation / State change, Interaction / Door state |

| Префикс графиков | Счётчики |
|---|---|
| Lighting / | Total Lights, Visible Lights, Culled Lights, Static Lights, Dynamic Lights, Transient Lights, Cache Hits, Cache Misses, Cache Hit Rate, Cache Invalidations, Rebuilt Lights, Rays Per Frame, Tile Queries Per Frame, Sector Tests, Vertices, Triangles, Draw Calls, Mesh Memory, Cache Memory, Frame Time |
| Shadows / | Total Occluders, Visible Occluders, Static Occluders, Dynamic Occluders, Dirty Occluders, Dirty Chunks, Candidates, Segments, Polygons, Merged Geometry, Cache Hit Rate, Draw Calls, Frame Time, Occlusion Update ms |
| Rendering / | Shader Passes, RenderTarget Switches |

Время указано в миллисекундах, память — оценка ёмкости буферов в байтах без аллокатора и видеопамяти. Cache Hit Rate исключает transient. В полосе Shadows учитываются источники с тенями. Frame Time для Shadows измеряет пересборку мешей с тенями, Occlusion Update ms отдельно показывает обновление препятствий и подготовку вида. Dirty Occluders считает записи изменённых ячеек, длинная стена может дать больше одной. Polygons — число перестроенных источников. Rays Per Frame и Tile Queries Per Frame относятся к прежним вызовам баллистики, сейчас равны нулю по конструкции. Вместо них нагрузку показывают Candidates, Segments и Sector Tests. Shadows / Draw Calls равен нулю для объединённого прохода. Rendering считает явные проходы и переходы целей для света, bloom и финальной композиции, без скрытых переключений драйвера. GPU-дорожка в этой работе не записывалась.

## Файлы этой доработки

Все пути относительно GameLL, кроме docs в корне репозитория.

- Новое ядро — `src/lighting/{Lighting.h,Lighting.cpp,Occlusion.h,Occlusion.cpp,Visibility.cpp,Renderer.cpp}`. Новые шейдеры — `Assets/Shaders/light.vert` и `Assets/Shaders/light.frag`.
- Данные мира и ECS — `src/{Map.h,Map.cpp,C_LightSource.h,C_Interactable.h,C_Interactable.cpp,S_Lighting.h,S_Lighting.cpp,S_Interaction.cpp}`.
- Встраивание в рендер и редактор — `src/{State_Game.cpp,Window.h,Window.cpp,PostProcessor.cpp,GUI_Viewport.cpp,dev/GUI_Tileset.cpp}`.
- Диагностика — `src/dev/{Profiler.h,Profiler.cpp,TracyGL.h}`. В `src/EntityManagerNew.cpp` и `src/S_SheetAnimation.cpp` добавлены только измерения. В `src/Ballistics.cpp` уточнён путь к Profiler.h. В `src/ResourceManager.h` обработан CRLF в таблицах путей.
- Сборка и проверки — `CMakeLists.txt`, `GameLL.vcxproj`, `GameLL.vcxproj.filters`, `benchmarks/LightingBench.cpp`, `tests/Unit/LightingTests.cpp`, `tests/Integration/{ShadowLayersTests.cpp,ContentTests.cpp}`. Списки Visual Studio синхронизированы также с уже существовавшими файлами скелета и профайлера. Самостоятельная сборка через .sln не проверялась.
- `docs/{LightingArchitecture.md,ShadowArchitecture.md,LightingMigration.md,LightingProfiling.md}` и четыре CSV, ссылки на которые приведены выше.
