# Tomb Raider: Anniversary Coop Mod

Online coop for the PC version of Tomb Raider: Anniversary, for up to 4 players.

It is a plugin based on [TRLAU-menu-hook](https://github.com/TheIndra55/TRLAU-menu-hook) by TheIndra55, and does not change any game files.

> **Work in progress.** Expect bugs, and keep a copy of your save games. See [Status](#status) for what has been played and what has not.

## Features

* Host or join over the internet or a local network, up to 4 players
* See the other players with their animations and name tags
* Players are solid, and collide with each other
* Shared enemies: everybody fights the same ones
* Shared cutscenes: when one player starts one, everybody sees it
* Shared checkpoints: players who join are taken to the host's checkpoint, whatever their own save says
* Shared mission items: cogs, keys and the holes they go into
* Optional tether, so nobody gets too far away from the host
* Play as another character: 10 people (Lara's outfits, Doppelganger, Golden Lara, Natla), 10 animals and 7 monsters

## Requirements

* Windows and the Steam version of Tomb Raider: Anniversary. Other versions have not been tried.
* Every player needs their own copy of the game and the **same build** of this mod.

## Installation

Every player does this:

1. Download the Anniversary ZIP from the [TRLAU-menu-hook releases](https://github.com/TheIndra55/TRLAU-menu-hook/releases). Development used v2.6. It contains the loader this mod needs.
2. Extract it into the game folder, next to `tra.exe`. In Steam: right-click the game, Manage, Browse local files.
3. Copy `TRAE-Menu-Hook.asi` from this mod into the same folder and replace the existing file.

The game must be closed while you copy, because it locks the plugin file.

To uninstall, delete the files you added and verify the game files in Steam.

## Playing

Press **F8** in the game to open the menu. Everything is in the **Coop** window.

**Host**

1. Enter your name and click **Host game**.
2. Forward **UDP port 27777** in your router to your PC, and allow the game in the Windows firewall. This is not needed for a local network, apart from the firewall.
3. Give the others your IP address.
4. Start or load a game.

**Join**

1. Enter your name and the host's address, and click **Join game**.
2. Start or load any game. You are taken to the host's checkpoint.

### Keys

| Key | What it does |
|---|---|
| F8 | Open or close the menu |
| F7 | Go to the host, when you have joined |
| F6 | Show debug text |
| Left mouse button | Attack, when playing as an animal or monster |

### When somebody dies

* **A player who joined dies:** only that player goes back to the checkpoint. Mission items and filled holes stay.
* **The host dies:** everybody goes back to the last checkpoint, and so do the mission items.

## Options

Options are saved in `TRAE-Coop.ini` in the game folder, under `[Coop]`.

| Option | Default | Meaning |
|---|---|---|
| `Name` | `Player` | Your name |
| `Address` | | Last host you joined |
| `Port` | `27777` | UDP port |
| `Character` | `-1` | Character you play as, `-1` lets the game choose |
| `Tether` | `1` | Host: keep players close |
| `TetherDistance` | `6000` | Host: how far players can go |
| `SyncEnemies` | `1` | Share enemies |
| `SyncWorld` | `1` | Share cutscenes and checkpoints |
| `SyncItems` | `1` | Share mission items, needs `SyncWorld` |

The three `Sync` options have to be added by hand. Set one to `0` to find out which part causes a problem.

## Status

| Part | State |
|---|---|
| Players, tether, name tags | Played online |
| Collision, cutscenes, checkpoints, enemies | Played online |
| Changing character, animals and monsters | Not played yet |
| Shared mission items | Tested outside the game, not played yet |

### Known limits

* Doors and switches only match again at checkpoints.
* Weapons and medkits are not shared.
* Enemies that a level script adds while you play are not shared.
* Larson, Pierre, Kold and Kid can't be played, because the game only has cutscene animations for them.

## Troubleshooting

* **"No answer from the host":** check the address, the forwarded UDP port and the host's firewall.
* **The sound is gone:** press F8 and click **Restore sound**.
* **You are stuck or lost:** press F7 to go to the host.

When you report a bug, add `TRAE-Coop.log` from the game folder of every player. It is overwritten each time the game starts. It contains player names, so look through it before you post it.

## Building

The plugin is built on Linux with MinGW. These commands expect this repository in `coop`:

```sh
sudo apt install git g++-mingw-w64-i686-posix

git clone https://github.com/TheIndra55/TRLAU-menu-hook hook
cd hook
git checkout 61dbd8c96304cf117bd7f1ae7c5d51816691a32f
git submodule update --init
git apply ../coop/src/hook-coop.patch
git -C vendor/patterns apply "$PWD/../coop/src/vendor-patterns.patch"

# Headers which are spelled differently on Linux
mkdir -p compat out
for name in Windows Commctrl Shlwapi Psapi; do
  echo "#include <$(echo $name | tr A-Z a-z).h>" > compat/$name.h
done

FLAGS="-O2 -mstackrealign -DTRAE -DNDEBUG -DIMGUI_IMPL_WIN32_DISABLE_GAMEPAD -Icompat -Isrc -Ivendor/minhook/include -Ivendor/patterns -Ivendor/jitasm -Ivendor/imgui -Ivendor/imgui/backends"
CXXFLAGS="-std=c++17 -fms-extensions -msse2 -D__int8=char -D__int16=short -D__int32=int -D__non_rtti_object=bad_typeid -fpermissive -w -fno-access-control -fno-operator-names -include algorithm -include cstring"

for file in $(cat ../coop/src/list); do
  object=out/$(echo "$file" | tr / _).o
  case "$file" in
    *.c) i686-w64-mingw32-gcc-posix -include string.h $FLAGS -c "$file" -o "$object" ;;
    *) i686-w64-mingw32-g++-posix $CXXFLAGS $FLAGS -c "$file" -o "$object" ;;
  esac
done

i686-w64-mingw32-g++-posix -shared -static -s -o TRAE-Menu-Hook.asi out/*.o -ld3d9 -lgdi32 -ldwmapi -limm32 -lole32 -luuid -lws2_32
```

[ENGINE-NOTES.md](src/ENGINE-NOTES.md) describes how the game works inside, and how each part of the mod uses that.

## Credits

* [TRLAU-menu-hook](https://github.com/TheIndra55/TRLAU-menu-hook) by TheIndra55 and contributors
* [MinHook](https://github.com/TsudaKageyu/minhook), [Dear ImGui](https://github.com/ocornut/imgui), [Hooking.Patterns](https://github.com/ThirteenAG/Hooking.Patterns) and [jitasm](https://github.com/TombRaiderModding/jitasm)

## License

[GPL-3.0](LICENSE), the same as TRLAU-menu-hook.

This is a fan project. It is not affiliated with or endorsed by the owners of Tomb Raider, and contains no game files.
