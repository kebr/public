# Anniversary engine notes (tra.exe, sha256 7461663a..., PECompact packed, base 0x400000)
Static reading of unpacked code. Not yet confirmed in a running game.
- Player instance pointer: 0x83833C (GameTracker+0xC), about 1,410 code references.
- Player state pointer: 0x86C90C, about 3,570 references. Set at 0x59D8F4 by player init to a 0x11E0 byte per-instance allocation + 0x70 (allocation at instance+0x23C). Init also overwrites 0x83833C.
- So a second real Lara would overwrite the globals. Remote players should be puppets without player logic, or globals must be saved/restored round spawning.
- Spawn: INSTANCE_BirthObjectNoParent 0x45BA90. Game loop: 0x454AC0.
- Instance: position +0x10, rotation +0x30, object +0x94, animComponent +0xF4, data +0x1C0, intro id +0x1D0, extraData +0x23C.
- AnimProcessor sections at +0x120; section elapsed time +0x28.
- Lara outfits are separate objects (lara_classic, lara_sport, lara_legend, ...).

## Confirmed in game (2026-12-30)
Player instance pointer, position, z rotation, section 0 animation and time read correctly.

## Puppets (static reading, test pending)
- Player behaviour comes from a table at 0x666A50 (0x1C stride), index Object+0x10. Index < 0 gives generic callbacks (idle animate + draw).
- Birth with functionTableID = -1 gives a Lara without player code.
- Player init 0x59D670 also destroys (instance+0xA4 & 0x20000) and clears player globals, so it is hooked to skip instances without extraData (+0x23C).
- instance+0xA8 & 0x20000: not saved. +0xA4 & 0x20: remove at end of frame. +0xB2: unit. +0xDC/+0xE0: hidden draw groups.
- 0x4BE5B0(instance) removes from a player-only list that birth adds to (cap 50).
- Set unit: 0x458C90(instance, unit). Player has 8 whole-body animation sections; the default init uses 1.

## Confirmed in game (build 3)
Puppets spawn, move and animate. Last log covered unit 38 only, so area change and death are not shown by it.

## Networking (build 4)
- src/coop/Net: UDP, host is player 0 and relays latest states at 30 Hz. Default port 27777. Tests: net-test.cpp, tether-test.cpp (Linux, loopback).
- Loaded unit lookup: 0x5DA880(unit) -> StreamUnit* or null. Player health: *(0x86C90C)+0x6C0. Control enabled: 0x666C34.
- No code found that moves loaded units, so world coordinates should match between machines.

## Sharing the world (build 5, static reading, not run yet)
- Save memory: working copy *0x88F370, last checkpoint *0x88F374, 0x17C00 bytes each, ends with 0xDEADBEEF. Header at *0x895404: used length +4, level number +0xA, area name +0x10, event variables +0x2B8. This is what goes into a save file.
- Save checkpoint 0x5C6760(0), restore 0x5C5A60(fromFile), wipe 0x5C3460. LevelDone 0x4542B0(6) = go back to the last checkpoint, like dying.
- Checkpoint objects: message 0x800032 with 1 activates and saves. Query 0x57 on the player gives the last one: area name, ID at +0x14.
- Cutscenes: start 0x4207E0(name, flag), found by name, 1 when it starts. Playing: 0x420050. The main loop starts level openings itself (return address 0x460A1F).
- Enemies: ObjectData family 0xDAF0, behaviour table entry at 0x666BA0: process 0x496BF0, collide 0x497040, extra collide 0x497460. Damage 0x4CBF80(instance, direction, amount, type), kill 0x4CBE40(instance, direction, flag), switch on 0x4B62E0. Hit points extraData+0x14A0. Switched off: +0xA8 & 0x20000000.
- Instance ID +0x1D0: below 0x4000 comes from the level and is the same everywhere, from 0x4000 it is a counter.
- Intros: level->terrain numIntros/introList, stride 0x70, ID +0x54, flags +0x5C. Spawn 0x45B720(intro, unit, 0).
- Move an instance with its collision body: 0x5D9BA0(instance, aligned vector).
- Not shared yet: doors, switches and pickups between checkpoints, enemies made by scripts (ID from 0x4000).

## Lost sound when another player dies (fixed in build 6)
- Kevin played build 5 with a friend: sharing works. When the friend died, Kevin's game lost its sound.
- Animation events: 0x459D20(processor, section, message 6 or 7, info, data, instance). info & 0xF: 0 and 3 sound, 1 effect (0x447BE0, id in the first byte), 2 sound control (id in the first short).
- Sound control 0x37 is {short id, short frames, int volume, int group} and calls 0x42D7A0, which fades a sound group for the whole game. 0x38 is pitch.
- pc-w\\lara.drm has 18 animations which fade groups 12, 6 and 9 to 0 over 60-90 frames and none which bring them back. Only a reload does (0x5CF910 -> 0x5CF800).
- A puppet plays those animations too, so the surviving player's game went silent. Build 6 keeps global events of puppets away (sound groups, screen fade, rumble, camera shake).
- Bigfile index: count, name hashes, then {size, offset / 2048, locale, 0}. Pieces are 0x9600000 bytes. Name hash: CRC32 poly 0x04C11DB7, name reversed.

## Characters (build 7, static reading, not run yet)
- Kevin's log of build 6 has a session with 3 players: volume events of other players were kept away.
- Ten objects run the player code, in this order in the behaviour table 0x666A50: lara, lara_dgang, lara_gold, lara_catsuit, lara_wetsuit, lara_legend, lara_aod, lara_sport, lara_natla, lara_classic. The four checked files all have 5 models, 451 animations, 103 patterns.
- 0x5A39A0 replaces the player with object ID *0x838768, scripts use it too (0x42FC80). It frees the old object, so all puppets are removed first. 0x5C4050 stores weapons in the working save header (+0x1C8), birth reads them back. Health is copied by the plugin.
- Save header +0x34 is the player's object. Clients put their own there when the host's save arrives.
- Object tracker 0x5DA260(name, -1): loads in the background, status 2 is loaded. Freed by the game when no instance uses it.
- Birth picks the player's skeleton only when object ID == *0x838764, so that is changed during the birth of a puppet.
- Heap is 256 MB, a character is about 7.5 MB.
- PlayerState.character added, protocol 3.

## Animals and enemies (build 8, static reading, not run yet)
- They lack Lara's animations, so the player stays Lara, hidden with +0xE0 = ~0 (also things attached to her, parent is +0xB8), and a creature without logic stands in her place.
- Much code takes object flags2 & 0x100000 as "enemy" and reads extraData without a check. Creatures are born from a copy of the Object header (0x80 bytes) without the enemy, target (flags 0x1000) and collision flags, functionTableID -1, data pointing to zeros.
- The game unloads an object when no instance points to it (0x5DA4B0). Ours point to the copy, so the original gets flag 0x8000 (never unload) as long as needed.
- Birth with numModels 0 leaves +0x9C (hit parts) null, so shots pass through.
- Enemy data (object data, family 0xDAF00002) points to 32 byte animation descriptions: number first, byte +0x14 is 1 once / 2 loop. Attack entries: +0x3C approach, +0x64 attack. That is where the numbers in Creatures.cpp come from.
- 0x4DE690(instance, section, animation, frame, blend frames), 0x4DE840(instance, section, speed). 0x4DFDF0(first instance) works out all models after everything has moved; positions are set again right before.
- Larson, Pierre, Kold, Kid, Natla (human) and other story characters only have 1-8 cutscene animations.
- PlayerState.attack added, characters go up to 26, protocol 4.

## Mission items (build 9)

- Player data `P = *0x86C90C`. Item slots 0..39 at `P + 0x3EC + slot*8` (instance pointer). 0..6 weapons and medkits, 8..39 mission items (8 cog, 9 eye of Horus, 10 scarab, 11 seal of Anubis, 12/13 ankhs, 14..18 Greek keys, 19..21 Scion, 22 lead, 23 gold, 24..26 fuses, 27 T-rex tooth, 28 bow, 29 arrow, 30 gear, 31/32 bucket, 33 piano spool, 34 gnomon, 35 wrench, 36 grapple, 37 journal, 38 maze map, 39 drill key).
- Count: int16 at item extraData + 0x4C. Pickup data: type 0x23 at +2, family 0xB00B at +4, slot byte +0x4D, maximum +0x64.
- `0x5B0C10(playerExtraData, pickup)` picks up; the first of a kind is attached to the player itself. `0x5319B0(instance, msg*)` handles messages of held items, 0x800120 uses one. `0x5B0890(slot, -1, count)` creates an item, quiet while byte 0x86DFF2 is 1. Message 0x40076 to the item sets its count, 0x40073 to the player removes a slot.
- Save memory: counts are bytes at +0x1D8 + slot - 5, bits of removed objects at +0x2E78 (`0x5C3C40(id, gone)`), `0x459820(instance)` removes for good.
- Holes, doors, switches: family 0xB00B, type 6. Item slot of a hole is byte data + 0x3A. State machine pointer at instance + 0x258: +4 current state, +8 state it is moving to. State: magic 0x2714, ID +2, transitions from +0x1C, count +0x18. Transition: magic 0x2776, ID +2, target state +0x14. Message 0x800091 (transition ID) plays a transition, 0x800090 (state ID) jumps. Level scripts poll the state with query 0xE9, so they react on every machine by themselves.
- `ItemBook.h` is the shared bookkeeping and has no game code in it. The host's word counts after 3 quiet seconds. When the host dies everybody goes back to the checkpoint, items too; when a client dies the items stay.
- Tests: `items-test.cpp` (4 simulated machines), `engine-test.cpp` (32 bit, maps the unpacked game code and runs Items.cpp against its real item and state machine routines; needs `fake/MinHook.h` and the unpacked exe).
- `SyncItems=0` under `[Coop]` in TRAE-Coop.ini switches it off.
