# Руководство разработчика

Для игрового персонажа сохраните прежние компоненты управления и событий. Добавьте бит 17. Например, у Agent3D маска 162815. Старый Skeleton остаётся битом 16.

```cpp
auto* system = systems.GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
entities.AddComponent(id, Component::Model3D);
auto* model = entities.GetComponent<C_Model3D>(id, Component::Model3D);
if (system && model && model->open(system->models, "clay.glb")) {
    model->style.scale = 37.f;
    model->style.rotation = 15.f;
    model->aliases["spine"] = "spine";
    model->weapons["WeaponDefault"] = "pistol.glb";
    model->equip(system->models, "WeaponDefault");
    model->preview = "reload"; // Пустая строка возвращает выбор по EntityState.
    int spine = model->node("spine"); // -1 обозначает отсутствие узла.
    sf::Vector2f worldMuzzle;
    if (system->TryGetAttachmentWorldPosition(id, "muzzle", worldMuzzle)) {
        // worldMuzzle находится в XY карты.
    }
}
```

Используйте `clip.reload=ИмяИзGLB` для переназначения клипа и `bone.spine=ИмяУзла` для верхнего слоя. `Instance::face` получает скорость, вектор прицела и наклон камеры. `prepareShot` обновляет направление и отдачу до получения muzzle. S_Weapon сохраняет проверки пути до дула.

На этапе расширения добавьте роли в функцию действия в ECS.cpp или вынесите её правила в данные. По-прежнему проверяйте `asset->clip(name)` и возврат -1. Длительности, loop и события окончания надо проверять отдельно.
