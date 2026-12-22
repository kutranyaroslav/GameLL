# Сборка, проверка и измерения

Команды выполняются из GameLL внутри корня репозитория, где находятся CMakeLists.txt, nav и Assets. Требуются компилятор C++17, CMake 3.20+, Git, SFML 2.x с OpenGL и дисплей. Первый запуск FetchContent загружает cgltf, GLM и GoogleTest. Для локальных зеркал задайте FETCHCONTENT_SOURCE_DIR_CGLTF, FETCHCONTENT_SOURCE_DIR_GLM и FETCHCONTENT_SOURCE_DIR_GOOGLETEST как абсолютные пути к их исходным каталогам. Именно так проводились локальные сборки. Версии зафиксированы в CMakeLists.txt.

## macOS и Linux

На машине проверки cmake и ninja взяты из CLion. Если они уже доступны в PATH, первые две строки можно пропустить. На Linux с системной SFML исключите параметр CMAKE_PREFIX_PATH.

~~~sh
export PATH="/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin:$PATH"
export PATH="/Applications/CLion.app/Contents/bin/ninja/mac/aarch64:$PATH"
cmake -S . -B build-on -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/sfml@2 -DGAMELL_ENABLE_3D=ON
cmake --build build-on --parallel 6
ctest --test-dir build-on --output-on-failure
ctest --test-dir build-on -R 'Model3D|Hybrid|ModelSockets|ModelMuzzle' --output-on-failure
./build-on/GameLL --map HYBRID
~~~

Параметр --map выбирает стартовую карту. Запустите игру из меню. Для короткого автоматического прогона и контрольного кадра используйте отдельную команду. Оконный тест может переместить указатель мыши.

~~~sh
./build-on/GameLL --map HYBRID --smoke 'game:40,where:1,press:Player_Moveright:65,where:1,press:Player_StopMoveright:8,press:Game_AimHold:15,aim:490:570:25,shot:hybrid.png:1,press:Game_Fire:2,press:Game_FireStop:30,press:Game_Reload:100,where:1,paused:8,game:5'
cmake -S . -B build-off -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/sfml@2 -DGAMELL_ENABLE_3D=OFF
cmake --build build-off --parallel 6
ctest --test-dir build-off --output-on-failure
./build-off/GameLL --map DEMO --smoke 'game:20,paused:5,game:5'
~~~

## Windows с MSVC

Команды для проверки на отдельной машине. В этой сессии проверялась только macOS. Требуется статическая SFML со всеми библиотеками, ожидаемыми исходным CMake.

~~~powershell
cmake -S . -B build-win -A x64 -DSFML_ROOT=C:/SFML-2.6.1 -DGAMELL_ENABLE_3D=ON
cmake --build build-win --config Release --parallel
ctest --test-dir build-win -C Release --output-on-failure
.\build-win\Release\GameLL.exe --map HYBRID
~~~

## Ручная приёмка

1. Сравнить DEMO при ON и OFF. Перемещаться, целиться и открывать инвентарь. В HYBRID камера следует за Agent3D. Увидеть Observer2D, Guard3D, синий деформируемый объект Skin3D, ящик, лампы, красно-белую стену. Проверить границы слоёв в движении. Направление курсора должно меняться независимо от шага.
2. Удерживать прицел, повернуться вокруг героя, выстрелить вплотную к стене, сменить оружие. Приоритет имеют попадания исходной Ballistics. Сравнить вспышку с концом ствола при удалённой цели. Для двери есть отдельный тест WeaponFlowTest.ModelMuzzleBeyondClosedDoorDoesNotBypassCover.
3. Открыть редактор, выбрать HYBRID и слой 3. Включить Edit entities, щёлкнуть маркер у основания модели. Перебрать команды из [06](06_API_Reference.md). Проверить остановку анимации, смену масштаба, затем сохранение только позиции карты. Использовать копию карты для проверки записи.
4. На целевой сборке с OpenBone повторить с реальным третьим типом. Для модели художника проверить список клипов, UV, ориентацию, scale, реальные веса и положения сокетов. Сохранить экспорт для регрессионного теста с разрешения автора.

## Фактический результат

На Apple M2 Pro, macOS, SFML 2.6.2, Apple Clang, OpenGL 2.1 Metal 91.7. Опыт с графической сессией, а не с изолированной безоконной средой.

| Конфигурация | Пройдено | Детали |
|---|---:|---|
| До правок, pr_test | 134/137 | Три ошибки данных перечислены в аудите |
| Release 3D ON | 157/157 | 104 unit и 53 integration, 9.00 с |
| Release 3D OFF | 137/137 | 93 unit и 44 integration, 7.44 с |
| UBSan, halt_on_error=1 | 157/157 | 9.69 с после исправления ItemCategory |
| leaks --atExit | 9/9 | В Hybrid.* и WeaponFlowTest.Model* обнаружено 0 утечек и 0 потерянных байтов |
| GameLL --smoke | HYBRID и DEMO | Процессы завершились штатно. При движении X изменился с 80 до 105.357 при Y=272. HUD после выстрела показал 11 патронов вместо 12 |

В отдельном прогоне открывался редактор, HYBRID присутствовала в списке. Все команды инспектора вручную не проверялись. На снимках проверены статическая сцена, изменившаяся поза, прицел, оружие и HUD. Тесты SFML сравнивают пиксели после камеры, перекрытия, альфа-смешивания, depth и GPU-деформации. Обновление позиции, смена состояния и выбор из инвентаря также проверены отдельно. Тесты не измеряют все возможные сочетания материалов и дверей.

AddressSanitizer не удалось запустить. У системного Clang 14 отказали перехватчики, у LLVM 20 истекло время запуска при обнаружении тестов. Подтверждена проверка с отдельным UBSan и системным leaks. Для воспроизведения UBSan используется чистый каталог.

~~~sh
CXXFLAGS="-fsanitize=undefined -fno-omit-frame-pointer" LDFLAGS="-fsanitize=undefined" cmake -S . -B build-ubsan -G Ninja -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/sfml@2 -DCMAKE_BUILD_TYPE=Release
cmake --build build-ubsan --parallel 6
UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-ubsan --output-on-failure
leaks --atExit -- ./build-on/GameLLIntegrationTests --gtest_filter='Hybrid.*:WeaponFlowTest.Model*'
~~~

## Модели и проверка экспортёра

python3 tools/make_models.py создаёт оригинальные тестовые файлы. GLB skin имеет отдельный корневой mesh, два сустава и верхние вершины с влияниями 0.1 и 0.9. В GLB agent используются только иерархические части. crate.gltf содержит буфер data URI. missing.gltf намеренно указывает на отсутствующее изображение.

[Модуль экспортёра](https://github.com/JannisX11/blockbench/blob/a9603c8f144de07ef2fad03102fe0ef648ff014e/js/lib/GLTFExporter.js) Blockbench 5.2.4 запускался с Three.js 0.129.0 на созданной в памяти сцене. tools/exporter_probe.cjs предоставляет окружение FileReader и подставляет PNG для canvas. Это проверяет реальный сериализатор GLB, но не чтение .bbmodel, конвертацию групп в Armature или работу интерфейса. Результат exporter.glb содержит индексированную геометрию, UV0, PNG, материал, родительские связи, локальный перенос и вращение spine с LINEAR. У этого примера нет skin. В тесте проверяется иерархия, даже когда ребёнок записан в файле раньше родителя.

~~~sh
npm install --prefix build-probe --ignore-scripts three@0.129.0 gltf-validator@2.0.0-dev.3.10
NODE_PATH="$PWD/build-probe/node_modules" node tools/exporter_probe.cjs /path/to/blockbench
./build-on/GameLLUnitTests --gtest_filter='Model3D.*'
~~~

Валидатор Khronos 2.0.0-dev.3.10 проверил семь положительных файлов. В каждом 0 ошибок и 0 предупреждений. Для синтетических моделей есть информационные замечания о bufferView.target и пустых узлах. Сокеты должны оставаться пустыми. Не отправляйте закрытые модели художника на внешние сервисы без разрешения.

## Профилирование

Запустить ./build-on/GameLL3DBench. Стенд рисует только экземпляры agent.glb с ходьбой и верхним слоем aim на текстуру 960×540. На персонажа приходится 19 примитивов и композиция, внутреннее разрешение 128×128. На каждую нагрузку выполнены 15 кадров прогрева и 100 измеренных кадров. Загрузка CPU 0.50846 мс, повторное обращение к кэшу 0.00308 мс.

| Моделей | CPU до ожидания, мс | Анимация, мс | Отправка рендера, мс | GPU, мс | Валидных GPU | С glFinish, мс | Вызовов | RSS, МиБ |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 0.250 | 0.0025 | 0.248 | 0.150 | 73 | 1.033 | 20 | 23.58 |
| 5 | 0.733 | 0.0098 | 0.723 | 0.717 | 100 | 1.771 | 100 | 24.44 |
| 10 | 1.338 | 0.0191 | 1.319 | 1.147 | 99 | 2.401 | 200 | 25.78 |
| 25 | 2.984 | 0.0461 | 2.938 | 2.983 | 100 | 4.216 | 500 | 28.91 |
| 50 | 5.879 | 0.0912 | 5.788 | 5.595 | 100 | 6.859 | 1000 | 32.03 |

CPU измеряет прошедшее время на основном потоке, включая возможное ожидание в драйвере. GPU измерен через GL_EXT_timer_query и усреднён только по ненулевым успешным ответам. Небольшие серии менее надёжны. glFinish применяется только в стенде. Время CPU и GPU частично перекрывается, складывать их нельзя. RSS относится ко всему процессу. Для отдельного игрового запуска на 303 кадрах получены среднее 5.09 мс, p50 2.80 и p95 6.01 мс, включая смену состояний и снимки. Это не прогноз FPS для другого контента.

В отдельной конфигурации с Tracy 0.15.0 зарегистрированы 84 905 зон. CSV подтверждает все 10 имён из задания и единственную загрузку геометрии на GPU. Следующее направление оптимизации — уменьшить число примитивов и смен состояния, затем повторить стенд с тем же кадром.

~~~sh
cmake -S . -B build-tracy -G Ninja -DCMAKE_BUILD_TYPE=Release -DGAMELL_TRACY=ON -DTracy_DIR=/opt/homebrew/opt/tracy/lib/cmake/Tracy -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/sfml@2
cmake --build build-tracy --parallel 6
./build-tracy/GameLL3DBench &
tracy-capture -a 127.0.0.1 -o hybrid.tracy
tracy-csvexport hybrid.tracy > zones.csv
~~~

## Windows после merge pr_test
Собирайте из каталога с CMakeLists.txt через Developer PowerShell для VS. Путь SFML должен указывать на x64-комплект с библиотеки для выбранной конфигурации.

```powershell
cmake -S . -B build-win -G Ninja -DCMAKE_BUILD_TYPE=Release -DGAMELL_ENABLE_3D=ON -DSFML_ROOT=C:/SFML-2.6.1
cmake --build build-win --parallel
ctest --test-dir build-win --output-on-failure
.\tools\run-hybrid.ps1 -BuildDirectory build-win
.\build-win\GameLL3DBench.exe
cmake --build build-win --target GameLLLightingBench
```

Для OFF используйте отдельный каталог со значением `-DGAMELL_ENABLE_3D=OFF`. Для Tracy используйте существующую опцию `GAMELL_PROFILE=ON` и установленный в этом проекте ThirdParty/tracy. Снимите одинаковый сценарий в Debug и Release, сохраните p50/p95. В HYBRID проверьте клавишами F5/F6 все десять клипов, затем ходьбу с ПКМ, стрельбу у преграды, переключение оружия и OpenBone-наблюдателя. Прежние числа Apple в верхней части относятся к исходной интеграции.
