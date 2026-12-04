# 🧵 IsrionCloth — Chaos Cloth Plugin for Unreal Engine 5.8

<div align="center">

![IsrionCloth Live Preview in UE 5.8 Static Mesh Editor](docs/preview.png)

**Интерактивный плагин автоматической симуляции тканей на базе нативного Chaos Cloth для Unreal Engine 5.8.**  
*Interactive automatic cloth simulation plugin powered by native Chaos Cloth for Unreal Engine 5.8.*

<br>

[![UE 5.8](https://img.shields.io/badge/Unreal%20Engine-5.8-0e1128?style=for-the-badge&logo=unrealengine)](https://www.unrealengine.com/)
[![Release](https://img.shields.io/github/v/release/Mmitekk/IsrionCloth?style=for-the-badge&color=2ea043)](https://github.com/Mmitekk/IsrionCloth/releases)
[![Platform](https://img.shields.io/badge/Platform-Win64-1f6feb?style=for-the-badge)](#)

---

### 🌐 Выберите язык / Select Language:

[![Русский](https://img.shields.io/badge/Язык-Русский-1f6feb?style=for-the-badge)](#-русский)
&nbsp;&nbsp;&nbsp;&nbsp;
[![English](https://img.shields.io/badge/Language-English-2ea043?style=for-the-badge)](#-english)

---

</div>

<details open>
<summary><h2 id="-русский">🇷🇺 Русский</h2></summary>

Плагин для **Unreal Engine 5.8**, позволяющий превращать любые `StaticMesh` (шторы, тюль, одежду, простыни, покрывала, флаги — включая высокополигональные модели из Tripo / Nanite) в готовые нативные **Chaos Cloth** ассеты прямо в окне **Static Mesh Editor** с живым предпросмотром, кистью весов, режимом укрытия персонажа, кастомными каналами коллизии и обновлением из GitHub Releases.

---

### ✨ Ключевые возможности

- **Режим прямо в Static Mesh Editor** — анализ сетки, автоматическая сварка открытых UV-швов (`FMergeCoincidentMeshEdges`) и децимация физической прокси-сетки.
- **8 физических пресетов тканей** — Тюль / Вуаль, Лёгкая штора, Плотная штора, Лёгкая одежда, Плотная одежда, Простыня / Скатерть, Покрывало / Одеяло, Флаг / Знамя.
- **Ползунки веса ткани и силы симуляции** — мгновенная подстройка плотности, жёсткости изгиба, демпфирования, парусности и амплитуды движения.
- **Кисть ручной настройки весов** — `Кисть (Paint)`, `Сгладить (Smooth)`, `Закрепить (Pin 0)`, `Залить остров (Fill)`, геодезический режим по поверхности, симметрия по X, Undo/Redo и сохранение/загрузка разметки в JSON.
- **Live Preview прямо в Static Mesh Editor** — нативная симуляция Chaos Cloth в реальном времени с настраиваемым ветром, турбулентностью и стабильной самоколлизией (сферический Self-Collision с автоматическим отсечением по позе покоя, без «взрыва» двусторонних штор).
- **Режим укрытия (Hide & Drape)** — опция *«Обволакивать персонажа (укрытие)»* строит единую гладкую защитную капсулу вокруг тела и головы игрока, снижает трение для плавного скольжения и держит жёсткие тезеры, чтобы ткань красиво накрывала спрятавшегося персонажа без зацепов и протыкания.
- **Кастомные каналы коллизии** — выбор любого стандартного или пользовательского канала из `Project Settings → Collision` (`ClothCollisionObjectType` + `InteractionCollisionChannels`).
- **Русскоязычные подсказки (`ToolTip`)** на каждом поле компонента, структур настроек, перечислений и DataAsset-профиля `DA_*_ClothProfile`.
- **Обновление с GitHub Releases в один клик** — кнопка в панели плагина проверяет последний именной релиз на GitHub, скачивает обновление и сразу проставляет актуальную версию в `IsrionCloth.uplugin`.

---

### 📦 Установка

1. Скачайте последний релиз из [GitHub Releases](https://github.com/Mmitekk/IsrionCloth/releases) или клонируйте репозиторий в папку плагинов проекта:
   ```bash
   git clone https://github.com/Mmitekk/IsrionCloth.git YourProject/Plugins/IsrionCloth
   ```
2. В `.uproject` убедитесь, что включены встроенные плагины `GeometryScripting`, `ChaosCloth` и `IsrionCloth`.
3. Соберите проект (`Development Editor`, Win64) и откройте Unreal Engine 5.8.

---

### 🚀 Быстрый старт

1. Откройте любой `StaticMesh` (например, шторы) в **Static Mesh Editor** и нажмите **Isrion Cloth** на верхней панели.
2. Выберите **Пресет ткани** — плагин автоматически проанализирует меш, сошьёт открытые UV-швы и сгенерирует карту весов (пурпурный = закреплено, синий → голубой → жёлтый → белый = свободно).
3. Подправьте ползунки **Вес ткани**, **Сила симуляции**, **Макс. ход**, при необходимости подкрасьте зоны **Кистью** и проверьте результат кнопкой **«Включить Live Preview»**.
4. При необходимости включите **«Обволакивать персонажа (укрытие)»** и выберите **Канал коллизии**.
5. Нажмите **«Сгенерировать Cloth Asset»**, а затем **«Поместить Cloth Actor на активную сцену»** (либо перетащите созданный `DA_*_ClothProfile` из Content Browser прямо на уровень).

---

### 📁 Создаваемые ассеты

| Ассет | Тип | Зачем нужен |
|---|---|---|
| `SKM_<Name>_Cloth` | `USkeletalMesh` | Готовая скелетная сетка с привязанным нативным Chaos Cloth, картой `MaxDistance` и корректными тангентами |
| `SK_<Name>_Cloth` | `USkeleton` | Минимальный однокостный скелет (`root`), требуемый Unreal Engine для Chaos Cloth |
| `DA_<Name>_ClothProfile` | `UIsrionClothProfileAsset` | Паспорт ткани (хранит ссылку на `SKM`, пресет, ползунки, каналы коллизии, режим укрытия и веса). **Перетащите его в уровень** — автоматически заспавнится готовый `AIsrionClothActor` |

> **Важно:** перетаскивайте на уровень **`DA_*_ClothProfile`** (или используйте кнопку *«Поместить Cloth Actor на активную сцену»*), а не сырой `SKM_*_Cloth` — обычный `SkeletalMeshActor` не включает наш компонент `UIsrionClothComponent` с автоматической коллизией с персонажем.

---

### 🎭 Режим укрытия (прятки за шторой) и кастомные каналы коллизии

- **Обволакивать персонажа (`bDrapeOverCharacters`):** вместо набора костей `PhysicsAsset` (между которыми двойная ткань может застревать) строит одну гладкую защитную капсулу от ног до макушки с настраиваемым зазором `DrapeClearanceCm` (по умолчанию `4 см`), низким трением скольжения (`<= 0.22`) и жёсткими тезерами (`TetherScale = 1.015`). Рекомендуется поставить *«Макс. ход»* `70–110 см` и включить **Two Sided** на материале шторы.
- **Каналы коллизии (`InteractionCollisionChannels`):** по умолчанию `Pawn` и `PhysicsBody`, можно выбрать любой кастомный канал из `Project Settings → Collision` прямо в панели Static Mesh Editor или задать список каналов в `DA_*_ClothProfile` / `UIsrionClothComponent`.

---

### 🧱 Работа с Nanite и высокополигональными моделями (Tripo и др.)

- **Nanite выключен:** плагин читает исходный `SourceModel` LOD 0 с цельной топологией, дополнительно сваривает открытые границы (`FMergeCoincidentMeshEdges`, без порчи UV) и безопасно упрощает прокси-сетку до `MaxSimTriangles` (по умолчанию `3000` тр.).
- **Nanite включён:** плагин автоматически использует оптимизированный `RenderData` LOD 0 с обязательной сваркой UV-швов перед упрощением, чтобы не загружать многомиллионный HiRes Nanite в ОЗУ.
- **Self-Collision:** использует сферическую самоколлизию Chaos Cloth (`bUseSelfCollisionSpheres`) с автоматическим подбором безопасного радиуса по медианной длине ребра и отсечением перекрывающихся вершин в позе покоя (`BuildSelfCollisionData`) — стабильно даже на тонких двусторонних шторах.

---

### 💻 Blueprint / C++ API

```cpp
ClothComponent->LoadFromProfile(MyClothProfile, true);
ClothComponent->SetFabricPreset(EIsrionClothFabricPreset::HeavyCurtain, false);
ClothComponent->SetFabricWeight(0.65f);
ClothComponent->SetSimulationStrength(0.95f);
ClothComponent->SetDrapeOverCharacters(true, 4.0f);
ClothComponent->SetInteractionCollisionChannels({ ECC_GameTraceChannel1, ECC_Pawn });
ClothComponent->ResetClothSimulation();
```

### 🔄 Обновление с GitHub Releases

Нажмите **«Обновить плагин с GitHub (vX.Y.Z)»** внизу панели `Isrion Cloth`. Плагин проверит последний именной релиз через GitHub Releases API, покажет список изменений, скачает архив релиза, обновит `Source/`, `docs/`, документацию и сразу пропишет новую версию в `IsrionCloth.uplugin` (кнопка сразу покажет `Обновлено до vX.Y.Z — перезапустите UE Editor`).

</details>

<details>
<summary><h2 id="-english">🇬🇧 English</h2></summary>

An **Unreal Engine 5.8** plugin that turns any `StaticMesh` (curtains, tulle, clothing, bedsheets, heavy blankets, banners — including high-poly Tripo / Nanite assets) into production-ready native **Chaos Cloth** assets directly inside the **Static Mesh Editor**, complete with Live Preview, a Weight Paint Brush, Hide & Drape character concealment mode, custom collision channels, and one-click GitHub Releases updates.

---

### ✨ Key Features

- **Integrated Static Mesh Editor Mode** — automatic mesh analysis, topological UV-seam welding (`FMergeCoincidentMeshEdges`) that preserves UV islands, and QEM simulation proxy decimation.
- **8 Physically-Tuned Fabric Presets** — Tulle / Veil, Light Curtain, Heavy Curtain, Light Clothing, Heavy Clothing, Bedsheet / Tablecloth, Heavy Blanket, Banner / Flag.
- **Fabric Weight & Simulation Strength Sliders** — live tuning of area density, bending/buckling stiffness, damping, aerodynamics, and blend weight.
- **Interactive Weight Paint Brush** — `Paint`, `Smooth`, `Pin (0)`, `Fill Island`, geodesic surface-only painting, X-mirror symmetry, Undo/Redo, and JSON markup save/load.
- **Live Chaos Cloth Preview** — synchronous real-time Chaos Cloth simulation inside the Static Mesh Editor viewport with gusting wind controls and safe rest-pose-culled sphere Self-Collision (no explosions on thin double-sided meshes).
- **Hide & Drape Mode (`bDrapeOverCharacters`)** — designed for stealth/hide-and-seek behind curtains: builds a single smooth full-height character envelope capsule (avoiding limb gaps that snag cloth), lowers friction for smooth gliding/release, and keeps tight LRA tethers to prevent rubber-band stretching.
- **Custom Collision Channels** — pick any standard or project-custom collision channel from `Project Settings → Collision` (`ClothCollisionObjectType` + `InteractionCollisionChannels`) supporting `PhysicsAsset`, `UCapsuleComponent`, `USphereComponent`, `UBoxComponent`, and custom-channel `UStaticMeshComponent`s.
- **One-Click GitHub Releases Updater** — checks GitHub Releases API for named releases, displays release notes, downloads the release archive safely without touching locked editor DLLs, and immediately writes the updated `VersionName` into `IsrionCloth.uplugin`.

---

### 📦 Installation

1. Download the latest named release from [GitHub Releases](https://github.com/Mmitekk/IsrionCloth/releases) or clone into your project's `Plugins/` folder:
   ```bash
   git clone https://github.com/Mmitekk/IsrionCloth.git YourProject/Plugins/IsrionCloth
   ```
2. Ensure `GeometryScripting`, `ChaosCloth`, and `IsrionCloth` are enabled in your `.uproject`.
3. Build `Development Editor` (Win64) and launch Unreal Engine 5.8.

---

### 🚀 Quick Start

1. Open any `StaticMesh` in **Static Mesh Editor** and click **Isrion Cloth** on the toolbar.
2. Select a **Fabric Preset** — the plugin analyzes geometry, welds open UV seams, and generates initial cloth weights (magenta = pinned, blue → cyan → yellow → white = free).
3. Adjust **Fabric Weight**, **Simulation Strength**, and **Max Distance**, refine weights with the **Brush**, and click **Live Preview** to test wind and motion immediately.
4. Optionally enable **Hide & Drape (`bDrapeOverCharacters`)** and choose your **Collision Channel**.
5. Click **Generate Cloth Asset**, then click **Place Cloth Actor in Active Level** (or drag the generated `DA_*_ClothProfile` asset directly from Content Browser into the level).

---

### 📁 Generated Assets

| Asset | Class | Purpose |
|---|---|---|
| `SKM_<Name>_Cloth` | `USkeletalMesh` | Ready-to-simulate SkeletalMesh with bound native Chaos Cloth, baked `MaxDistance` weight map, welded proxy mesh, and valid tangents |
| `SK_<Name>_Cloth` | `USkeleton` | Minimal single-bone (`root`) skeleton required by UE Chaos Cloth |
| `DA_<Name>_ClothProfile` | `UIsrionClothProfileAsset` | Cloth profile storing links to `SKM`, preset, sliders, collision channels, Hide & Drape settings, and weights. **Drag directly into the Level Viewport** to spawn a configured `AIsrionClothActor` |

---

### 🎭 Hide & Drape Mode & Custom Collision Channels

- **Hide & Drape (`bDrapeOverCharacters`):** builds a single smooth full-body/head collider envelope with configurable `DrapeClearanceCm` (default `4 cm`), smooth sliding friction (`<= 0.22`), 2 substeps, and tight LRA tethers (`TetherScale = 1.015`) so cloth drapes cleanly over a hiding character and slides off naturally without snagging. For best results behind curtains, use `MaxDistance >= 70–110 cm` and enable **Two Sided** on the curtain material.
- **Custom Collision Channels (`InteractionCollisionChannels`):** defaults to `Pawn` and `PhysicsBody`, and supports any custom `ECollisionChannel` defined in `Project Settings → Collision`.

---

### 🧱 Nanite, High-Poly Meshes & Self-Collision

- **Nanite OFF:** reads welded `SourceModel` LOD 0 topology, runs `FMergeCoincidentMeshEdges` (preserving UV islands), and decimates the simulation proxy to `MaxSimTriangles` (default `3000` tris).
- **Nanite ON:** safely reads `RenderData` LOD 0 and welds seam edges before simplification to avoid multi-million-triangle HiRes RAM spikes.
- **Self-Collision:** uses Chaos Cloth culled sphere self-collision (`bUseSelfCollisionSpheres`) with radius clamped to `<= 28%` of median edge length (`<= 0.60 cm`) and rest-pose culling (`BuildSelfCollisionData`), preventing explosions on thin double-sided curtains.

---

### 💻 Blueprint / C++ API

```cpp
ClothComponent->LoadFromProfile(MyClothProfile, true);
ClothComponent->SetFabricPreset(EIsrionClothFabricPreset::HeavyCurtain, false);
ClothComponent->SetFabricWeight(0.65f);
ClothComponent->SetSimulationStrength(0.95f);
ClothComponent->SetDrapeOverCharacters(true, 4.0f);
ClothComponent->SetInteractionCollisionChannels({ ECC_GameTraceChannel1, ECC_Pawn });
ClothComponent->ResetClothSimulation();
```

### 🔄 Updating via GitHub Releases

Click the **Update from GitHub** button at the bottom of the `Isrion Cloth` panel. It queries the GitHub Releases API, displays the latest release version and changelog, updates `Source/`, `docs/`, documentation, and `IsrionCloth.uplugin`, and updates the displayed version immediately while prompting an Editor restart/rebuild for C++ changes.

</details>
