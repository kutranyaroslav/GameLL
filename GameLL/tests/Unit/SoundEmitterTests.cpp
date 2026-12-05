#include <gtest/gtest.h>
#include <iostream>
#include <sstream>

#include "C_SoundEmitter.h"

TEST (SoundEmitter, SingleFrame)
{
    // Подготавливаем компонент и строку настройки.
    C_SoundEmitter emitter;

    std::stringstream input(
        "Attack_Gun=WeaponDefaultSingleShot:2"
    );

    // Вызываем настоящий парсер из игры.
    emitter.ReadIn(input);
    // Проверяем, сохранилось ли правильное имя звука.
    const std::string& soundName =
        emitter.GetSound(EntitySound::Attack_Gun);
    EXPECT_EQ(soundName, "WeaponDefaultSingleShot");
    EXPECT_TRUE(emitter.IsSoundFrame(EntitySound::Attack_Gun, 2));
    // Кадр 1 не указан: он не должен срабатывать.
    EXPECT_FALSE(emitter.IsSoundFrame(EntitySound::Attack_Gun, 1));

}