# Unreal Racing Sim

- An Unreal Engine 5.8 port of [racing-sim](https://github.com/fplatten/racing-sim), the Java open-wheel racing sim.
- **Two tracks:**
  - a 2.5-mile banked **oval**: Indy cars, a rolling start three abreast, pit stops;
  - a hilly 4.352-mile **Grand Prix circuit**: 1995-style Formula cars, a standing start behind five red lights.
- **Up to 33 cars,** with AI drivers and drafting.
- **The physics** is a line-by-line C++ port of the Java model at a fixed 240 Hz, on Unreal's physics thread.
- **Bot cars:** race your own AI drivers, written in Python, Java, C# or Lua ([below](#bot-cars-your-own-ai-drivers)).

## Play

- **Download** `RacingSim-v<version>-Win64.zip` from the [latest release](https://github.com/fplatten/unreal-racing-sim/releases/latest), unzip it and run `RacingSim.exe`. Keep the folder together.
- **Controls:**

  | Key | Action |
  |---|---|
  | `W` / `S` | Throttle / brake |
  | `A` / `D` | Steer (click the mouse wheel for mouse steering) |
  | `E` / `Q` | Shift up / down |
  | `T` | Automatic gearbox |
  | `R` | Reset |
  | `C` | Camera |
  | `G` | Graphics quality |
  | `H` | Help |
  | `Esc` | Menu |

- **Racing wheels and pedals:** DirectInput (Logitech, Thrustmaster, Fanatec …) and XInput work out of the box, with force feedback.
  - To remap, copy `controller.properties.example` to `controller.properties` next to the exe.
- **Command line:**

  | Option | Effect |
  |---|---|
  | `-Track=grandprix` | The Grand Prix circuit (`road` still works) |
  | `-Car=indy` / `-Car=f1` | Either car on either track |
  | `-PlayerPaint=N` | Another team's paint scheme |
  | `-Opponents=7 -Start=6 -Laps=5 -Pits=0 -Downforce=0` | Preset the menu |
  | `-QuickStart` | Skip the menu |
  | `-Autopilot` | The AI drives your car |
  | `-windowed -ResX=1600 -ResY=900` | A window instead of borderless fullscreen |
  | `-MouseSensitivity=1.5` | Scale mouse steering |

- **No sound?** If the log says `Falling back to null device`, untick *Allow applications to take exclusive control* in the speaker's Advanced properties.

## Bot cars: your own AI drivers

- **What a bot is:** a separate program that drives one car over a local TCP socket.
- **Shared with the Java game:** the protocol ([Docs/BotProtocol.md](Docs/BotProtocol.md)) is the same, so a bot written once races in both games.
- **The SDKs:**
  - the release's `RacingSim-bot-sdk-<version>.zip`: Python, Java, C# and Lua, each with a baseline bot;
  - or the Java repository's [bots/](https://github.com/fplatten/racing-sim/tree/main/bots) folder, with the full guide.

### Race a bot

**From the menu** (the easiest way):
1. **BOT DRIVER:** press Enter (or Right) to open the file browser and choose a bot file. Left removes it.

   | File | How it runs |
   |---|---|
   | `.json` | A trained policy (`policy.json` from training), run inside the game: no Python needed |
   | `.py` | With Python |
   | `.exe`, `.bat` / `.cmd`, `.jar` | As a program (`.jar` with `java -jar`) |

   - The game starts it, with `--port` set, and the status line shows when it has connected.
2. **BOT STARTS:** where it races: **YOUR CAR**, or a grid position (P1 = pole).
3. **Enter** on any other row starts the race.

**By hand**, for any number of bots:

1. **Start the game with the bot server on:** `RacingSim.exe -Bots=4510 -Track=grandprix`.
2. **Start your bot**, for example `python bots/python/examples/baseline.py`.
   - The menu lists connected bots.
   - Each takes an AI car from the back of the grid.
   - With `-BotPlayer` the first one drives your car.
3. **Watch:** the lines a bot sends in `control.debug.lines` are drawn over the track.
4. **Lost bots:** a bot that goes quiet for 2 s, or disconnects, gives its car back to the built-in AI.

- **Headless:** `-SimCheck -Bots=4510 -BotCount=1` waits up to 60 s for one bot, then races.
- **Scripted**, as if chosen on the menu: `-BotFile=<file> -BotSlot=<0 your car | grid position>` (works with `-SimCheck` too).
- **Change of track:** the chosen bot carries over (a program is started again for the new level).
- **Lap times:** the baseline bot laps the Grand Prix circuit in 120.0 s here and in 120.3 s in the Java game.

### Train a bot

- **Where:** training runs in the Java game, which can race headless and faster than real time. See [Train a bot](https://github.com/fplatten/racing-sim#train-a-bot).
- **The tools:**
  - a Gymnasium environment for your own learning code;
  - a ready-made PPO trainer;
  - `policy_bot.py`, which races the trained driver as an ordinary bot.
- **Race the trained driver here:** start `RacingSim.exe -Bots=4510`, then run:
  ```
  python tools/train/policy_bot.py tools/train/runs/ppo-grandprix-<time>/policy.json --port 4510
  ```

## Track limits (Grand Prix circuit)

- **Offence:** all four wheels off the tarmac for more than 0.5 s at racing speed.
- **Penalty:** power cut to 20% for 3 s, with a TRACK LIMITS message on the HUD.
- **Who:** every car, the same rule as the Java game. `-SimCheck` reports the field's penalties.

## AI parameters

- **Where:** `Content/AI/oval.properties` and `grandprix.properties`, the same files as the Java game's.
- **Tuning:** the values are tuned with headless races by the Java game's `tools/train/tune_ai.py`.
- **Overrides:** `-AiSling=2`-style options override one value; `-AiParams=<file>` loads a set.

## Build from source

- **Needs:** Unreal Engine 5.8, and Visual Studio 2022 Build Tools (C++ workload, .NET Framework 4.8 SDK).
- **Editor build:**
  ```
  "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" RacingSimEditor Win64 Development -Project="%CD%\RacingSim.uproject"
  ```
- **Shipping game, into `Package/`:**
  ```
  "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%CD%\RacingSim.uproject" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -archive -archivedirectory="%CD%\Package"
  ```
- **Content:** `Content/` is generated from `SourceArt/` by `Scripts/setup_content.py`. Rerun it after changing the art.
  ```
  "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" RacingSim.uproject -run=pythonscript -script="Scripts/setup_content.py" -unattended -nosplash
  ```
  - `SETUP_ONLY=livery` rebuilds only the paint material.
  - `SourceArt/`: the Java game's Blender models and textures, its baked Indy liveries, and generated textures (`java Scripts/BakeTextures.java SourceArt/Generated`, `python Scripts/make_decals.py`).
  - How the Grand Prix layout was made: `Scripts/grandprix_track/`.

## Headless checks

```
UnrealEditor-Cmd.exe RacingSim.uproject /Game/Maps/Oval -game -nullrhi -nosound -SimCheck -Cars=8 -Laps=5 [-Track=grandprix] [-Seconds=600]
UnrealEditor-Cmd.exe RacingSim.uproject /Game/Maps/Oval -game -nullrhi -nosound -WallCheck
```
- **`-SimCheck`:** an all-AI race. It prints the lap times, contacts, classification, track limits and the AI's race craft.
- **`-CarCheck [-Car=f1]`:** 0-60 / 0-100 mph, the stop from 200 mph and the top speed.
- **`-WallCheck`:** 54 wall hits, as the Java `gradlew wallCheck`.
- **Tuning overrides:** `-AiGrip=`, `-AiSling=`, `-AiBrakeGrip=`, `-AiPassLog`, `-PowerScale=` … (see `Sim/AIDriver.cpp`).

## Layout

| Folder | Contents |
|---|---|
| `Source/RacingSim/Sim` | Track geometry, vehicle model, AI driver, race logic (C++ ports of the Java classes) |
| `Source/RacingSim/Track` | Procedural tracks, ground shading, scenery, wall contact filter |
| `Source/RacingSim/Car` | Car pawn, tire smoke |
| `Source/RacingSim/Game` | Race director, game flow, HUD |
| `Source/RacingSim/Audio` | Procedural engine, tire and wind sound |
| `Source/RacingSim/Bot` | Bot server, sensors, bot-driven car (port of the Java `com.racingsim.bot`) |
