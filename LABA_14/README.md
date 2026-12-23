# LABA 14 — освещение (OpenGL 3.3 Core, C++20)

Сцена: рабочий стол студента ночью (луна в окне, ноутбук, кружка, тетради,
Мегатрон). Три источника (направленный, точечный, прожектор) и три модели
освещения (Phong, Toon, Rim).

Сейчас готовы загрузчик OBJ/MTL, сцена из 11 объектов, три источника света
и три модели освещения. Осталась полировка и отчёт.

## Сборка в Visual Studio 2026

1. Открыть `LABA_14.slnx`.
2. Выбрать конфигурацию `Release | x64`.
3. `F5`.

Пост-сборка сама копирует `assets/shaders`, `assets/textures`, `assets/fonts`
и DLL SFML в `x64/Release` (или `x64/Debug`).

CMake-сборка (`CMakeLists.txt`, папка `build/`) оставлена как альтернатива.

## Управление

- ЛКМ + движение мыши — орбита камеры, колесо — зум.
- `1` / `2` / `3` — освещение / нормали / UV.
- `Tab` — следующий объект, `Q`/`E` — поворот объекта (`Shift` — медленнее).
- `M` — модель освещения объекта: Phong → Toon → Rim.
- `L` — следующий источник, `K` — включить/выключить.
- Стрелки — позиция источника, `PgUp/PgDn` — высота,
  `Shift+стрелки` — направление.
- `-` / `=` — интенсивность, `[` / `]` — угол конуса.
- `C` — backface culling.
- `Esc` — выход.

## Командная строка

```
laba14.exe                                                  # интерактивно
laba14.exe --smoke 60 --width 1280 --height 720 --no-vsync --screenshot out.ppm
laba14.exe --mode 1 --screenshot normals.ppm --smoke 2      # режим нормалей
laba14.exe --yaw megatron 180 --screenshot meg.ppm --smoke 2
laba14.exe --view mug --screenshot mug.ppm --smoke 2
laba14.exe --only-light lamp --screenshot lamp.ppm --smoke 2
laba14.exe --object-model mug toon --view mug --screenshot mug_toon.ppm --smoke 2
laba14.exe --help
```

`--smoke N` рендерит N кадров со скрытым окном, проверяет пиксели и GL-ошибки,
печатает `SMOKE_OK` и завершается с кодом 0. `--yaw NAME DEG` задаёт стартовый
поворот объекта — удобно, пока ориентация импортированной фигурки не известна.

## Структура

```
src/core       AssetPath
src/platform   Window (SFML)
src/gfx        GL, шейдеры, меши, текстуры, камера, HUD,
               ObjLoader, GpuModel
src/scene      Scene, SceneBuilder (расстановка стола)
src/app        main, App, Options
assets         shaders, textures, fonts, models
tools          генераторы ассетов и превью
third_party    SFML 3.1, GLEW 2.3.1, GLM, stb_image
```

## Загрузчик

`gfx::loadObj` читает `v/vt/vn`, полигоны (триангуляция веером), отрицательные
индексы, `usemtl`/`mtllib`, `map_Kd`. Вершины дедуплицируются по тройке
индексов; если нормалей нет — считаются площадные сглаженные. Материалы
(Ka/Kd/Ks/Ns/Ke/d) и текстуры кэшируются по пути, так что несколько моделей
делят одну текстуру.

Сцена: 11 объектов, ~178 тыс. треугольников (из них Мегатрон — 174 тыс.),
загрузка ~2.5 с. По умолчанию Мегатрон стоит с `yaw 0`; лицо можно выставить
через `Q/E` или `--yaw megatron <угол>`.

## Ассеты

Модели с нормалями и UV: `desk`, `floor`, `wall` (окно с рамой), `laptop`,
`mug`, `notebook_a`, `notebook_b`, `pen`, `marker`, `lamp`, `megatron`.
У каждой модели свой `.mtl` с `map_Kd` на текстуру из `assets/textures`.

- `python tools/gen_textures.py` — процедурные текстуры (дерево, паркет,
  штукатурка, металл, керамика, бумага, экран ноутбука и т.д.);
- `python tools/gen_models.py` — OBJ/MTL с нормалями (виндинг автоматически
  согласован с нормалями, `bad_w=0`);
- `python tools/import_megatron.py` — переносит Мегатрона из
  `assets/import/megatron`, переписывает `mtllib`/`usemtl`, осветляет
  текстуру и кладёт её в `assets/textures/megatron_albedo.png`;
- `python tools/gen_font_atlas.py` — атлас HUD (кириллица, `°`, стрелки);
- `python tools/preview_assets.py` — контрольные листы
  `docs/models_sheet.png` и `docs/textures_sheet.png`.

## Освещение

Три источника, все параметры меняются в HUD:

| Источник | Тип | Положение / направление | Цвет | Интенсивность |
|---|---|---|---|---|
| Луна | направленный | `(0.35, -0.55, 0.75)` | холодный | 0.90 |
| Экран ноутбука | точечный | перед экраном, `kc/kl/kq = 1/0.45/0.35` | синеватый | 1.10 |
| Лампа | прожектор | у абажура, конус 18°/30° | тёплый | 2.40 |

Модели закреплены за объектами: Phong — стол, пол, стена, Мегатрон;
Toon — кружка и обе тетради; Rim — ноутбук, лампа, ручка и маркер.
Модель можно переключить на лету клавишей `M` (или `--object-model`).

В шейдере общий цикл по массиву источников (`lighting.glsl`):

```glsl
L = (type == directional) ? -dir : normalize(pos - P);
atten = 1 / (kc + kl*d + kq*d*d);
cone  = smoothstep(cosOuter, cosInner, dot(-L, dir)); // только spot
radiance = color * intensity * atten * cone;
```

Phong добавляет зеркальный член по вектору отражения, Toon квантует
`N·L` на три ступени, Rim добавляет Fresnel-кайму
`pow(1 - N·V, p)`. Итоговый цвет проходит Reinhard-тонмаппинг и гамму 2.2.

## Дальше

- финальная полировка сцены и ракурсов;
- скриншоты по источникам/моделям и README/отчёт;
- проверка на чистой сборке.
