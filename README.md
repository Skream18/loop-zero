# PERIOD ZERO

*"Every object that is created must one day be destroyed."*

A 3D time-loop game with a walkable campus, written in **C++17** with **raylib**, built around **object-oriented programming**.

It is 11:00 AM and your Object-Oriented Programming lecture has just begun. At 11:10 the professor's marker slips from his hand, time freezes, and it is 11:00 again. Only you remember. Something in the room is holding on to this moment. Find it, or attend this lecture forever.

The story happens inside one classroom. Outside it there are six campus areas you can explore in third person. Every model, texture and sound is generated in code, so there are no asset files at all.

---

## Running the game

### Requirements
- Windows 10/11 (also builds on Linux/macOS with any C++17 compiler)
- **CMake 3.24+**
- A C++17 compiler:
  - Visual Studio 2022 or newer (or the Build Tools)
  - *or* MinGW-w64 (MSYS2)
- An internet connection **the first time only**: CMake downloads raylib 5.5 automatically.

### Build
From the project folder:

```powershell
cmake -B build
cmake --build build --config Release
```

### Play
```powershell
.\build\Release\the_loop.exe      # Visual Studio
.\build\the_loop.exe              # MinGW / Ninja
```

The game opens on the main menu. Pick a mode and press **Enter**.

Progress (loops survived, journal, what you have learned) is saved next to the exe in `period_zero.sav`. Press **F9** in game to wipe it.

---

## Controls

| Key | Action |
|---|---|
| **WASD** / Mouse | Move / look |
| **Shift** | Run |
| **E** | Talk to someone close by, or use what you look at |
| **1 / 2 / 3 / 0** | Become **Abdur / Fahad / Sami** / yourself again |
| **Z / X / C** | The current character's three abilities |
| **5 / 6 / 7 / 8** | Lecture powers (once unlocked) |
| **Left click / Q** | Throw / drop what you hold |
| **R** | Wrestle a classmate (cartoon style) |
| **Hold G** | Fall asleep (skip ahead and dream of an earlier loop) |
| **Hold F** | Let time pass faster |
| **J** / **N** | Open the journal / write a note to yourself |
| **K** | Accuse someone (Detective and Impostor modes) |
| **Tab** | Free the mouse cursor |
| **Esc** | Pause menu (resume, main menu, quit) |

In conversations, press **1–5** to choose an answer.

### Teleport (F1–F7)
Jump straight to any place while you are playing:

| Key | Place |
|---|---|
| **F1** | Main classroom (the story) |
| **F2** | Cricket ground |
| **F3** | Sports complex (football, penalties, volleyball) |
| **F4** | Basement |
| **F5** | Outside Academic Block III |
| **F6** | Bus stand and parking |
| **F7** | Inside Academic Block III (classrooms 101–104, canteen, library) |

The keys don't work while the game is paused or during a conversation, and jumping away ends a match you are playing. On some laptops, hold **Fn** as well. You can also walk into Block III through its front door.

### Around the campus
The classroom's loop waits while you are out.

| Key | Action |
|---|---|
| **WASD** / Mouse | Move / turn the camera |
| **Shift** / **Space** | Sprint / jump |
| **E** | Pick up, sit, talk, open doors, flip switches, get into a vehicle |
| **Hold left click** | Build up power; let go to throw |
| **Hold right click** | Aim (shows where the throw will land) |
| **Q** | Drop what you hold |
| **F** | Get into or out of a vehicle; study at a library table; otherwise hold it to let the day fly by |
| **M** | Big map |

**Driving:** **W/S** accelerate, brake and reverse, **A/D** steer, **Space** handbrake, **H** horn, **L** headlights, **C** driver's view, **E** or **F** get out.

- **Vehicles.** Buses, sedans, hatchbacks and pickup trucks all drive differently. Crashes dent them and break windows, and so do thrown stones. Stop in the **Repair bay** at the bus stand to fix everything.
- **People.** About 70 students and staff, each with their own name and one of six personalities. They stroll, sit, chat, wait for the bus, go indoors, jump out of the way of cars, and walk with you if you ask.
- **Inside Block III.** Four classrooms (lights, fans, projector, whiteboard, chairs), a canteen where you buy food with rupees, a library with books to read, a water cooler, and stairs to the roof.

### Games
Read the **sports board** at the sports complex (**F3**), or walk up to a pitch and press **E**. Friends who are walking with you join your team. **Q** leaves a game.

| Game | Where | How to play |
|---|---|---|
| **Cricket** | Cricket ground (**F2**) | Two overs a side, or practise batting, bowling or fielding. **Bat:** left click as the ball arrives, with **A** leg side, **D** off side, **S** block, **Shift** to lift it; **E** runs. **Bowl:** aim with the mouse, **1–4** picks the style, hold and release left click for speed (too long is a no-ball). **Field:** run with **WASD**, catch with **E** or left click, then left click throws to the keeper and **E** to the bowler's end. |
| **Football** | Sports complex | Five-a-side, 3 or 6 minutes. **WASD** dribble, hold and release left click to shoot where you look, **E** pass or call for a pass, **Space** tackle, **Shift** sprint. |
| **Penalties** | Sports complex | Five each, then sudden death. Aim with the mouse, hold left click for power. In goal, dive with **A** / **D**. |
| **Volleyball** | Sports complex | Three-a-side, first to 11 by two points, or practice. Run to the ring; left click passes or sets; **Space** then left click spikes. Hold and release left click to serve. |

**Esc → Settings** has the volumes, mouse sensitivity, field of view, day length, shadows, and rebinding for the movement, jump, sprint, E and F keys. Settings are kept in `period_zero_settings.txt`.

---

## The game

### The loop
The lecture runs from 11:00 to 11:10. One game minute is one real minute, and holding **F** speeds it up.

At 11:10 the marker drops and the world freezes. A white flash follows, and everything resets: people, furniture and anything you broke. Your **journal** is the only thing that survives. It records what you learn, and those facts unlock new choices in later loops.

### The characters
| Character | Personality | Abilities when you switch into them |
|---|---|---|
| **Abdur Rehman** | Can't stay quiet; interrupts, jokes, turns round to chat | **Distract** the professor, start class **Chatter** (covers noise), **Shove** a bench |
| **Fahad Ahmed** | Calm and composed; leaves for chai at 11:03 every loop | **Tea run** (brings back a spare marker), **Switch off** lights/fans/projector/AC, exact **Time check** |
| **Sami Munir** | Always taking notes | **Take notes**, **Decode** tiny or hidden writing, **Ask a question** (skips the lecture ahead) |
| **The Professor** | Teaching his last lecture | Not playable |

Puzzles need several characters working together. For example:
- Fahad switches the fans off so Sami can read the writing under a blade.
- Abdur shoves a bench so Sami can read the scratch underneath.
- Abdur's chatter covers the noise while someone smashes the clock at exactly 11:07.

### Lecture powers
Each OOP topic unlocks a power once you understand it (hear it again in a later loop):
- **Encapsulation:** see inside locked things.
- **Inheritance:** learn what someone is holding on to.
- **Polymorphism:** make the clock, projector or fan behave differently.
- **Constructor:** keep an object through the reset.

### Do anything
You can do all of the following, and the professor scolds you while your classmates react:
- write on the whiteboard (it comes back faintly next loop)
- throw paper planes
- wrestle classmates (something drops from their pocket)
- smash the clock
- sleep through the lecture
- flip the switchboard

A **chaos meter** fills up as you go. When it's full, the room glitches and shows you a secret.

### Game modes
| Mode | What changes |
|---|---|
| **Story** | The full mystery, with gentle hints. Release everyone's hold on the moment in one loop, then ask the professor to call the destructor. |
| **Horror** | Dim lights, a silent faceless professor, classmates who move only when you look away, and something that hunts you at 11:09. |
| **Chaos Sandbox** | No timer, low gravity, giant markers, and a wrestling tournament. |
| **Detective** | No hints, lying classmates, and a random culprit. Accuse with **K**. |
| **Exam Rush** | Each loop is shorter. Answer OOP quiz questions to buy time. |
| **Impostor** | One classmate is a copy with a small difference. Spot it before the reset. |

---

## How it works

### Project layout
```
src/
  main.cpp            window, audio device, menu -> game loop
  core/               Game (main loop), Renderer, LightingSystem (GLSL shader),
                      MeshLibrary, TextureBank (all textures drawn in code), Transform
  areas/              The campus areas, BlockInterior, AreaKit (trees, buildings...), Crowd, NavGrid (A*)
  sports/             Sport (shared rules, Athlete, SportBall) -> Cricket, Football,
                      Penalties, Volleyball
  vehicles/           Vehicle (driving, collisions, damage, windows) -> Bus, Sedan, Hatchback,
                      PickupTruck; Fleet
  roam/               Third-person mode: Avatar + camera, TimeOfDay, SkyDome, ShadowMap,
                      Throwables (physics, particles), RoamHud (mini-map)
  world/              Classroom, Room, SeatRow / Seat, Fixtures (fan, clock, AC, screen...),
                      Furniture, SceneObject base classes
  actors/             NPC base, Professor, Students (Abdur, Fahad, Sami), Echo,
                      HumanoidBody + BodyMeshes (procedural human bodies), Pose, Cast
  loop/               LoopClock, LoopManager, LectureScript, Journal (save file)
  dialogue/           Dialogue trees and Conversation
  gameplay/           World (facade + event bus), Ability, CharacterSwitcher,
                      Sandbox (props, clues, whiteboard), Puzzles, Powers,
                      Reactions, GlitchDirector
  modes/              GameMode + the six modes
  audio/              Synth (sound generator) and AudioManager
  ui/                 Hud, MainMenu, SettingsScreen
```

### Object-oriented design
- **Inheritance and polymorphism.** `SceneObject` → `PlacedObject` → every piece of furniture and fixture. `NPC` → `Professor`, `AbdurRehman`, `FahadAhmed`, `SamiMunir`, `Echo`. Each class overrides `Update()`, `Draw()` and `Think()`, so the game updates and draws everything through one base pointer. Outdoors, `Area`, `Vehicle` and `Sport` work the same way: `Bus` is a `Vehicle`, `Cricket` is a `Sport`.
- **Abstract classes and interfaces:**
  - `Ability` (nine concrete abilities)
  - `LecturePower` (four powers)
  - `Puzzle`
  - `GameMode` (six modes)
  - `Interactable`, `Clue` and `Prop`
  - `Playable`, an interface the students implement through multiple inheritance (`NPC` + `Playable`)
- **Composition.** A `SeatRow` has `Seat`s. An `NPC` has a `HumanoidBody` and a `DialogueTree`. `Classroom`, `Cast` and `Sandbox` own their objects through `std::unique_ptr`.
- **Encapsulation.** The `Journal` alone owns the save file. The `Renderer` alone issues draw calls. The `LightingSystem` alone talks to the shader.
- **Design patterns:**
  - **Observer:** `LoopListener` and `EventListener` (the event bus in `World`).
  - **Strategy:** `GameMode`.
  - **Facade:** `World`.
  - **Template Method:** `Ability::TryUse`, where the cooldown check calls a virtual `Use`.
  - **State:** NPC activities and the loop phases.
  - **Factory functions:** `MakeMode`, `MakeBrassKey` and others.
- **RAII.** Every GPU and audio resource (meshes, textures, sounds) is freed in a destructor, and there is no manual `new`/`delete`.

### Rendering
- A custom GLSL shader: warm multi-light Blinn-Phong, fake ambient occlusion in corners, haze, ACES tone mapping, a grey "frozen time" effect, and mood dimming for Horror mode.
- The room is built from cubes, cylinders, quads and a rounded "slab" mesh, sized to match reference photos of a real classroom.
- **Characters** are **lofted meshes**: a stack of ellipses joined into one smooth surface, giving a shaped head, a tapered torso, limbs, hands with fingers, and shoes. They hang on a joint skeleton (pelvis → spine → head and arms, pelvis → legs). Animation is forward kinematics. Each character fills in a `Pose` every frame, and the body blends smoothly towards it.

- **Outdoors**, the sun, sky, lamps and lit windows follow a 24-hour clock. The sun casts shadows through a shadow map.

### Sound
`Synth` generates every sound from oscillators, noise and filters:
- footsteps, glass, the door creak, switch clicks, crowd noise, chimes and the freeze boom
- **mumble voices**: short vowel syllables in each character's own pitch and speed

`AudioManager` positions the sounds in 3D (volume by distance, left/right pan) and streams a continuous room tone of fans, AC hum and, in Horror mode, a drone.

---

## Testing options

Any of these skips the menu. They are useful for checking things quickly.

```powershell
.\build\Release\the_loop.exe --shot 3 --delay 3          # screenshot camera preset 3, then quit
.\build\Release\the_loop.exe --at 9.9                     # start just before 11:10
.\build\Release\the_loop.exe --mode 1                     # 0 Story 1 Horror 2 Sandbox 3 Detective 4 Exam Rush 5 Impostor
.\build\Release\the_loop.exe --possess 2                  # start as Sami
.\build\Release\the_loop.exe --power fp                   # fans + projector off
.\build\Release\the_loop.exe --loop 6 --flags xray        # later loop, X-ray on
```

```powershell
.\build\Release\the_loop.exe --autotest | Out-Host         # plays through the controls (PASS/FAIL); add 1-5 for one part
.\build\Release\the_loop.exe --area 5 --hour 18.5          # bus stand at sunset
```

Other options:
- `--game GO` with `--area 1` or `2` starts a game (G = 0 cricket, 1 football, 2 penalties, 3 volleyball; O = menu option); `--roam auto` lets the computer play for you.
- `--roam hold,throw,aim,map,stats,drive,cockpit,gas,turn` sets up outdoor situations; `stats` shows FPS and draw calls.
- `--talk` starts a conversation with whoever the preset camera is looking at.
- `--chaos V` starts with the chaos meter at V.
- `--flags a,!b` pre-learns facts (`a`) or sets flags for this loop (`!b`).
