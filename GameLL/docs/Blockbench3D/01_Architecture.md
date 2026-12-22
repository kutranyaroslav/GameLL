# Архитектура
```mermaid
flowchart LR
  M[Map] --> E[EntityManagerNew]
  E --> C[C_Model3D]
  C --> A[S_Model3DAnimation]
  A --> R[S_Renderer]
  R --> G[OpenGL 3D]
  G --> Q[CPU 3D при сбое]
  Q --> B[OpenBone]
  B --> S[SpriteSheet]
```
[EntityManagerNew](../../src/EntityManagerNew.cpp) создаёт компонент по битовой маске. [Importer](../../src/Model3D/Import.cpp) читает cgltf и переносит данные в неизменяемый Resource. Manager кеширует общую геометрию, изображения и клипы. Instance хранит локальные и глобальные трансформации, часы клипов и слои.

[S_Renderer](../../src/S_Renderer.cpp) подготавливает команды в порядке слоя и Y. Перед отдельной 3D-моделью он сбрасывает накопленный батч. [Renderer](../../src/Model3D/Renderer.cpp) пробует OpenGL с depth и прозрачной композицией. [SoftwareRasterizer](../../src/Model3D/Software.cpp) использует ту же геометрию, матрицы и глубину. После отказа обоих рендеров пробуется OpenBone, затем SpriteSheet. Сцена остаётся под действием существующего света и камеры. OpenBone и SpriteSheet используют прежние системы.
