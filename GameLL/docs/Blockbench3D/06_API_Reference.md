# API и координаты

## Добавление модели

1. Скопируйте GLB в Assets/Models или сохраните каталог glTF со всеми соседними файлами. Используйте доверенные игровые ресурсы. Импортёр читает относительные файлы с диска.
2. Скопируйте Assets/Entities/Agent3D.entity в новое имя. Измените Name и имя GLB. Для декора подходит Crate3D.entity. Добавление бита 17 к ранее существующей маске выполняется через OR с 131072. У Operative получается 162815. У Position без других компонентов получается 131073.
3. Поместите Entity на карту строкой ENTITY Agent3D 80 272 3. Для существующего игрока замените одно размещение. Карта допускает только одного игрока. Для позиционирования через редактор используйте Place entity.
4. Образец строки компонента приведён ниже. Путь задаётся относительно Assets/Models. Обязательные поля идут в порядке файл, масштаб, смещение по X, смещение по Y и поворот в градусах. Токены без пробелов.

~~~text
Component 17 agent.glb 37 0 33 0 clip.walk=walk bone.spine=spine weapon.WeaponDefault=pistol.glb weapon.Shotgun=rifle.glb resolution=128 pitch=32 ambient=1.15 shadow=0.56 smooth=0 dither=0
~~~

| Параметр | Значение |
|---|---|
| clip.<роль> | Имя в animations. По умолчанию совпадает с ролью, затем используется idle или bind pose |
| bone.<роль> | Точное имя узла. Поиск чувствителен к регистру, возвращается первое совпадение |
| weapon.<ID> | Имя GLB из Assets/Models по строковому ID ItemManager |
| resolution | Размер внутренней стороны, округление вверх к 64, 128, 256 или 512. Меньший размер увеличивает пикселизацию |
| pitch | Угол к горизонтали от 5 до 85 градусов, по умолчанию 32 |
| ambient | Множитель цветового канала 0…2 перед 2D light map |
| shadow | Радиус тени относительно масштаба 0…2. Ноль отключает тень |
| smooth, dither | 0 или 1. По умолчанию оба выключены. smooth влияет на основной атлас |

## Время жизни и вызовы

Все операции с ECS и отрисовкой предполагают главный поток. Заголовки лежат в src/Model3D. В сборке OFF всегда закрывайте обращения условием GAMELL_ENABLE_3D.

| Интерфейс | Контракт |
|---|---|
| Model.h, model3d::load(file) | Получает полный путь. Возвращает shared_ptr<const Resource> или выбрасывает std::runtime_error. Материал без файла получает пурпурный пиксель и предупреждение |
| Resource::find, Resource::clip | Индекс или −1. Node содержит parent и bind, order гарантирует обработку родителя до ребёнка |
| ECS.h, model3d::Manager::get(path) | Хранит weak_ptr по нормализованному пути. Последний владелец освобождает CPU-ресурс. Для принудительной перезагрузки освободить все его экземпляры |
| C_Model3D::open(manager,name) | Загружает новую независимую Instance, при ошибке сохраняет предыдущую. Поле enabled переключает представление при наличии спрайта |
| C_Model3D::equip(manager,item) | Выбирает отдельную модель по строковому ID. Смена предмета заменяет Pose оружия. Пустой ID снимает оружие |
| Animation.h, Layer::play(resource,index,repeat,transition) | transition в секундах. Смена клипа сохраняет предыдущую позу для смешивания. Время экземпляра масштабируется speed, paused останавливает таймер |
| Instance::setMask(node), face(motion,aim,pitch), update(seconds) | Локальные TRS, потом смешивание, поворот и отдача, затем глобальные матрицы. Отрицательный индекс отключает верхний слой |
| S_Model3DAnimation::Update(dt) | Автоматический выбор клипа в SystemManager. При переопределении preview указывается буквальное имя из glTF |
| Renderer::draw(target,anchor,style,draws) | Рисует в текущем sf::View, возвращает false при недоступном контексте или FBO. draws содержит ссылки, их нельзя хранить после замены pose |
| C_Model3D::point(name,local) | Получает смещение от C_Position с учётом style.offset. Сначала ищет точку на оружии |
| S_Model3DAnimation::TryGetAttachmentWorldPosition(id,name,out) | Возвращает мировую точку или false. В S_Weapon при неудаче остаётся MuzzleOffset |

### Пример вызова из C++

~~~cpp
#ifdef GAMELL_ENABLE_3D
#include "Model3D/ECS.h"
bool ReadMuzzle(SystemManager& systems, EntityId id, sf::Vector2f& world) {
    auto* models = systems.GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
    return models && models->TryGetAttachmentWorldPosition(id, "muzzle", world);
}
void InstallAttachmentProvider(SystemManager& systems,
    std::function<bool(EntityId, const std::string&, sf::Vector2f&)> lookup) {
    auto* models = systems.GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
    if (models) models->legacyAttachment = std::move(lookup);
}
#endif
~~~

Для реального OpenBone передайте функцию, работающую с его менеджером. Время жизни захваченного объекта должно покрывать все обращения. Перед уничтожением менеджера снимите callback через InstallAttachmentProvider(systems, {}). В этой версии проверен пользовательский callback. Реализация C_Skeleton отсутствует.

## Поза и проекция

Правосторонние оси. X направлен вправо, Y вверх, перед модели +Z. Плоскость карты соответствует XZ. В метрах glTF центр между подошвами равен (0,0,0). В 2D якорь стоп равен C_Position + offset. Для центрированной коллизии Agent3D выбран сдвиг 33 вниз. Это визуальная настройка, исходная AABB не меняется. При расчёте расстояния до стен всегда используйте позицию и коллайдер, а не экранную высоту узла.

~~~text
local = T * R * S
global = parentGlobal * local
root = rotationY(yaw + radians(rotationOffset))
rigidPoint = root * global[node] * vertex
skinPoint = root * sum(weight[k] * global[joint[k]] * inverseBind[k]) * vertex
weaponPoint = root * global[weapon_socket] * weaponGlobal[node] * origin
x2 = anchor.x + offset.x + scale * x
y2 = anchor.y + offset.y + scale * (sin(pitch) * z - cos(pitch) * y)
u = (x + 2) / 4
v = (3 + sin(pitch) * z - cos(pitch) * y) / 4
~~~

В формулах sin и cos получают радианы. u и v отсчитываются от верхнего левого угла текстуры после коррекции SFML. Растеризация использует ортографические границы X от −2 до 2 и Y от −1 до 3. Пиксель сцены вычисляется через target.mapCoordsToPixel(world, view). Для пикселя окна нужно также применить масштаб вывода scene в окне. Отладочные линии и muzzle используют ту же Style::project. Для заданного вектора прицела вычисляется atan2(dx × sin(pitch), dy). Поворот верхней части ограничен 1.25 радиана в обе стороны, остальное передаётся корню. Это поворот по направлению, без расчёта IK на точку прицела в ближнем бою.

S_Renderer идёт по существующему списку и учитывает elevation. Сортируется исходный Y позиции, визуальное смещение его не меняет. При ручном телепорте без события движения вызывайте SortDrawables. FBO с depth 24 запрашивается у SFML и используется повторно для каждого класса разрешения. Между моделями нет общей глубины. OPAQUE и MASK пишут depth, BLEND тестирует глубину без записи. Прозрачные части идут в порядке модели, пересекающееся стекло может потребовать отдельной сортировки. Композиция использует предумноженный цвет. На выходе восстанавливаются целевой framebuffer и состояние для sfml-graphics. Внешний пользовательский проход с произвольным состоянием OpenGL требует собственной изоляции.

## Состояния и редактор

Walking → walk, Run и Run_Crouch → run, Targeting и Targeting_Run → aim, Attack_Gun и Attack_Crouch → shoot, Attack_Melee → melee, Reload → reload, Hurt → hurt, Dying → death, Interacted → interact. Остальное → idle. Верхний слой получает aim, shoot, reload, melee и interact при наличии соответствующего клипа и spine. Время перехода основного слоя 0.12 с, верхнего 0.08 с. Логика шага, crouch, завершения атак и событий кадров управляемого агента продолжает использовать лист Operative. Для полностью самостоятельного боевого персонажа без листа потребуется перенос событий окончания атаки.

В редакторе откройте Edit entities и выберите маркер. Изменения свойств предназначены для предпросмотра. Переносите удачные параметры в общую конфигурацию .entity вручную. Позиция сохраняется существующим механизмом карты.

| Клавиша | Действие |
|---|---|
| F1 | Следующий GLB или glTF в корне Assets/Models |
| F2 / F3 | Масштаб с шагом 2 |
| F4 | Смещение поворота на 15° |
| F5 | Следующий клип, затем Auto |
| F6 | Пауза или продолжение |
| F7 | Скорость от 0.25× до 2× |
| F8 | Иерархия и красная точка дула |
| F9 | Спрайт или модель, если есть оба компонента |
| F10 | Следующие восемь узлов, включая точки оружия |
