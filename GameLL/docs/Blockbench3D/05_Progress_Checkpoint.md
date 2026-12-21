# Контрольная точка GameLL

**CURRENT STAGE:** 11. Реализация на доступной базе и техническая документация завершены. Для производственной приёмки нужны фактические ресурсы и исходники расширенной версии движка.

**COMPLETED:** Созданы документы до правки исходников (коммит c54598d), импорт GLB и glTF 2.0, два пути анимации, отрисовка OpenGL в сцене SFML, управление моделью через ECS, слои, отдача, оружие, привязки, поддержка light map, тестовая карта, инспектор, тесты, замеры и захват Tracy.

**ARCHITECTURAL DECISIONS:** Ветка feature/blockbench-3d-integration начинается от origin/pr_test 069ca6f. Ветка уже содержала Ballistics, тесты и DEMO. Переход на main в исходной рабочей копии не выполнялся. У управляемого агента сохранён лист Operative для игровых событий и отката. C_Position остаётся двухмерной. Модель и оружие делят глубину в кадре персонажа. GPU-ресурсы привязаны к общим данным, каждый размер буфера используется повторно.

**BUILD STATUS:** Release ON и OFF, UBSan и отдельный Release с GAMELL_TRACY=ON собраны на macOS с SFML 2.6.2. Конфигурации MSVC/SFML 2.6.1 и Linux требуют отдельного прогона.

**TEST STATUS:** До изменений 134/137. После изменений 157/157 ON, 137/137 OFF, 157/157 UBSan. В 9 интеграционных проверках leaks сообщил 0 байтов утечек. Проверены движение и боевые действия, запуск редактора и DEMO без 3D. В профиле зафиксированы все 10 зон. Числа и методика в [04](04_Testing_Guide.md).

**KNOWN ISSUES:** У доступных веток нет реализации OpenBone. legacyAttachment проверен через callback. Протестирован автономный экспортёр на синтетической сцене, отсутствует приёмка реального .bbmodel. У редактора временные настройки и непроверенный вручную полный цикл F1–F10. Сохраняются исходные предупреждения ресурсов DEMO. ASan не прошёл запуск. Профиль импорта, ограничения альфа-смешивания и зависимости листа перечислены в [06](06_API_Reference.md) и [07](07_Troubleshooting.md).

**NEXT EXACT STEP:** При получении модели художника создать Assets/Entities/Artist3D.entity на основе Agent3D.entity, заменить строку Component 16 и проверить clip.* и bone.* через C_Model3D::ReadIn. Добавить в tests/Integration/Model3DTests.cpp проверку загрузки реального файла, имени muzzle, двух фаз шага и положения стоп. Для версии с OpenBone первым делом сверить бит 16 в src/ECS_Types.h и подключить поиск точки к S_Model3DAnimation::legacyAttachment в месте инициализации реального SkeletonManager.

**REMAINING TASKS:** Приёмка на целевых ОС, проверка собранной сцены с тремя типами персонажей, ручной проход инспектора, ASan на совместимом toolchain. Для расширения до IK добавить постобработку после смешивания в Instance::update перед финальными матрицами. Для большого количества персонажей оптимизировать число отдельных примитивов с опорой на стенд.

**RESUME INSTRUCTIONS:** Использовать корень с GameLL.sln и подпапку GameLL с CMakeLists.txt. Не подменять локальную рабочую копию CLion. Читать [аудит](00_Architecture_Audit.md), [план](01_Integration_Plan.md), [реализацию](02_Step_By_Step_Implementation.md), [гайд художника](03_Artist_Export_Guide.md). Из подпапки запустить команды из [04](04_Testing_Guide.md), затем GameLL --map HYBRID. Команда git diff 069ca6f HEAD из корня показывает весь объём интеграции.

## FILES CREATED

- `Assets/Entities/Agent3D.entity`
- `Assets/Entities/Crate3D.entity`
- `Assets/Entities/Guard3D.entity`
- `Assets/Entities/Observer2D.entity`
- `Assets/Entities/Skin3D.entity`
- `Assets/Models/agent.glb`
- `Assets/Models/crate.glb`
- `Assets/Models/crate.gltf`
- `Assets/Models/exporter.glb`
- `Assets/Models/missing.gltf`
- `Assets/Models/pistol.glb`
- `Assets/Models/rifle.glb`
- `Assets/Models/skin.glb`
- `Assets/maps/HYBRID.map`
- `docs/Blockbench3D/00_Architecture_Audit.md`
- `docs/Blockbench3D/01_Integration_Plan.md`
- `docs/Blockbench3D/02_Step_By_Step_Implementation.md`
- `docs/Blockbench3D/03_Artist_Export_Guide.md`
- `docs/Blockbench3D/04_Testing_Guide.md`
- `docs/Blockbench3D/05_Progress_Checkpoint.md`
- `docs/Blockbench3D/06_API_Reference.md`
- `docs/Blockbench3D/07_Troubleshooting.md`
- `docs/Blockbench3D/licenses/GLM.txt`
- `docs/Blockbench3D/licenses/Tracy.txt`
- `docs/Blockbench3D/licenses/cgltf.txt`
- `probes/Model3DBench.cpp`
- `src/Model3D/Animation.cpp`
- `src/Model3D/Animation.h`
- `src/Model3D/ECS.cpp`
- `src/Model3D/ECS.h`
- `src/Model3D/Import.cpp`
- `src/Model3D/Model.h`
- `src/Model3D/Profile.h`
- `src/Model3D/Renderer.cpp`
- `src/Model3D/Renderer.h`
- `tests/Integration/Model3DTests.cpp`
- `tests/Unit/Model3DTests.cpp`
- `tools/exporter_probe.cjs`
- `tools/make_models.py`

## FILES MODIFIED

- `CMakeLists.txt`
- `GameLL.vcxproj`
- `GameLL.vcxproj.filters`
- `nav/Weapons.cfg`
- `nav/audios.cfg`
- `src/ECS_Types.h`
- `src/EntityManagerNew.cpp`
- `src/GUI_Viewport.cpp`
- `src/GUI_Viewport.h`
- `src/Items.h`
- `src/S_Renderer.cpp`
- `src/S_Renderer.h`
- `src/S_Weapon.cpp`
- `src/SystemManager.cpp`
- `tests/Integration/WeaponFlowTests.cpp`
- `tests/Integration/known_missing.txt`
