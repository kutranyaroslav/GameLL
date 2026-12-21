# Проверки
Из GameLL/ запускайте cmake -S . -B build и cmake --build build, затем ctest --test-dir build --output-on-failure. На macOS добавьте -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/sfml@2. Требуется доступ к дисплею. Сравните с базой из аудита. Повторите в отдельном build-off с -DGAMELL_ENABLE_3D=OFF. Оставьте старые тесты включёнными.
