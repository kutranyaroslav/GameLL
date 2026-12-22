# Запуск и новый персонаж

1. В Windows из каталога GameLL с CMakeLists.txt запустите в PowerShell `powershell -ExecutionPolicy Bypass -File tools/run-hybrid.ps1 -BuildDirectory cmake-build-debug`. Скрипт использует уже собранный GameLL.exe. Выберите «Новая игра». Флаг `-NoOverlay` отключает диагностику, `-Backend cpu` выбирает программный растеризатор.
2. На macOS из того же каталога запустите `GAMELL_3D_OVERLAY=1 ./build-release/GameLL --map HYBRID` после сборки и подключения зависимостей этой ветки.
3. Откройте Assets/Models/clay.bbmodel в Blockbench. Начните с Generic Model, добавьте группы root, pelvis, spine, head и ветви конечностей, установите pivot в суставах. В Animate создайте по клипу на действие и проверьте, где стоят ключи. Для rigid-экспорта оставьте конвертацию групп в Armature выключенной.
4. Экспортируйте Binary glTF (GLB) с текстурами и клипами в Assets/Models. Создайте .entity по Agent3D.entity. Skeleton сохраняет номер 16. Для Model3D добавьте бит 131072 и строку Component 17 с путём относительно Assets/Models.
5. На HYBRID замените имя Agent3D на имя файла новой сущности. Оставьте одного игрока. В редакторе нажмите Edit entities, выберите актёра на слое 3, F5 меняет клип, F6 останавливает его, F8 показывает кости.
