# `libduel_eng`: duel rules and state

`libduel_eng` is loaded at `0x09E6B800` alongside `libduel_mgr` and `libduel_draw`. This module owns the duel's rules and mutable state; its field-card records live at `0x09F79D1C`, with one `0x14`-byte slot per zone and player records `0xFAC` bytes apart.

## Current C++ swaps

| C++ name | Original | Purpose |
|---|---:|---|
| `ReadCardSlotFlag9` | `FUN_09f49ca0` | Reads bit 9 from the selected field-card slot's state word. The meaning of this bit is still unknown. |
| `FindCardEffectEntry` | `FUN_09f462c8` | Walks an indexed effect list and returns the matching entry when its kind is 0–5. |
| `FindCardEffectEntryOfKind` | `FUN_09f4631c` | The same search, restricted to one kind. |
| `FindCardEffectEntryByValue` | `FUN_09f46378` | Finds kind 1/2 entries with no extra flags, optionally matching the 16-bit value. |
| `CountCardEffectEntries` | `FUN_09f4640c` | Counts entries of kind 0–5 with a given effect code. |
| `CountCardEffectEntriesByValue` | `FUN_09f464b4` | Counts entries by effect code and 16-bit value. |
| `HasFieldZoneEffectFromSource` | `FUN_09f45878` | Checks a field zone's kind-10+ effects for an entry tagged with a given source player and zone. |
| `HasFieldCardEffect` | `FUN_09f465c0` | Tests whether a field-card slot has an effect code. |
| `HasFieldCardEffectWithValue` | `FUN_09f4670c` | Tests for a kind 0–5 entry with the effect code and value. |
| `HasFieldCardEffectOfKind` | `FUN_09f4679c` | Tests for an effect code in one exact kind. |
| `HasFieldCardEffectKind1Or2` | `FUN_09f467f0` | Tests for a kind 1/2 entry with no extra flags, regardless of value. |
| `HasFieldCardEffectKind1Or2WithValue` | `FUN_09f46844` | Tests for a kind 1/2 entry with no extra flags and a matching value. |
| `GetFieldCardEffectValue` | `FUN_09f46898` | Looks up an effect code on a player's field-card slot and returns its 16-bit value, or `-1` when absent. |
| `IsCardNameRestricted` | `FUN_09f4faec` | Checks active field slots for card `0x1368`, compares card ids through `CardIdsEquivalent`, and tests the restriction's effect value. |
| `FindDeckIndexByUid` | `FUN_09f4a6b8` | Searches the selected player's deck for a card instance UID and returns its index, or `-1`. |
| `GetEffectiveFieldCardId` | `libduel_eng_EA6BA0BA` | Resolves the card id after the duel's identity-changing field effects and restriction checks. |
| `FindExtraDeckIndexByUid` | `FUN_09f4a72c` | Scans the player's Extra Deck UID entries and returns the matching index, or `-1`. |
| `FindGraveyardIndexByUid` | `FUN_09f4a7a0` | Scans the player's Graveyard UID entries and returns the matching index, or `-1`. |
| `FindZoneFIndexByUid` | `FUN_09f4a814` | Scans the player's Zone F UID entries and returns the matching index, or `-1`; the pile's gameplay meaning is not mapped. |
| `FindHandIndexByUid` | `FUN_09f4a888` | Scans the player's hand UID entries and returns the matching index, or `-1`. |
| `CanPayCardCost` | `FUN_09f438d8` | Rejects restricted card ids; otherwise compares the player's LP with 124 times the number of active `0x132C` cards, as in the EU generated body. |
| `CardHasAttribute` | `FUN_09f49e18` | Compares a card's attribute, read through the `CardAttribute` ehsys import, with a requested code; preserves the original a1 register value across the import call. |
| `IsActiveFieldCardWithId` | `FUN_09f4c238` | Matches an effective card id, applies the field-slot eligibility mask, then checks the per-slot suppression bit. |
| `IsFieldCardTargetSelectable` | `FUN_09f4c338` | Checks the slot's +0x08 value and requires bit 1 in its state word to be clear; target-selection callers use it as an eligibility test. |
| `IsFieldCardCategoryInEffectSet` | `FUN_09f49cd8` | Uses flag 9 for three special card ids; otherwise asks the engine whether the card category belongs to its effect-capable set. |
| `CountActiveFieldCardsWithId` | `FUN_09f4c704` | Counts active matching card ids in the appropriate monster, spell/trap, or field-spell zones. |
| `CountOtherActiveFieldCardsWithId` | `FUN_09f4c490` | Counts active matches for one player while excluding one zone; field spells retain the original special case. |
| `CountActiveCardIdOnAllowedSides` | `FUN_09f4c984` | Counts across both sides or applies the two exclusion bits to count only allowed sides. |
| `IsDuelTargetAllowed` | `libduel_eng_331C6B94` | Checks continuous-effect and target-restriction records before allowing a monster or spell/trap zone as a target. |
| `CanSelectFieldZone` | `FUN_09f4e2c4` | Requires an empty zone, no occupied target override there, and approval from `IsDuelTargetAllowed`. |
| `CountSelectableMonsterZones` | `FUN_09f4e468` | Counts how many of the five monster zones pass `CanSelectFieldZone`; it does not apply the separate total-field-card cap. |
| `FirstSelectableMonsterZone` | `FUN_09f4e500` | Returns the first monster zone from the game's priority table that can be selected, or `-1`. |
| `CountAvailableMonsterZones` | `FUN_09f4e3b0` | Counts selectable monster zones, capped by card `0x16DF`'s total-field-card limit when active. |
| `CopyGuestWord` | `FUN_09f49e44` | Copies one 32-bit word between guest addresses (33 callers). |
| `GuestWordsEqual` | `FUN_09f49e64` | True when two guest words are equal. |
| `PlayerStateBit1` | `FUN_09f55cdc` | Bit 1 of the word at +0x11C of a player's record. |
| `IsGlobal7D4A8State6` | `FUN_09eaa4f4` | True when engine global `0x09F7D4A8` is 6 (meaning not mapped yet). |
| `IsGlobal7D4C8SetAndState11` | `FUN_09e9c844` | True when `0x09F7D4C8` is non-zero and `0x09F7D4D0` is 11 (104 callers). |
| `IsRecordBitDiffersAndState5` | `FUN_09e76edc` | Compares bit 0 of a record's byte +2 with `0x09F7D460`, then tests `0x09F7D46C == 5`. |
| `CurrentListItemAddress` / `IsCursorAtListEnd` | `FUN_09f62cd4` / `FUN_09f62d18` | Cursor helpers over the list at `0x09F7E00C` with counter `0x09F7E008`. |
| `SaveMonsterZones` / `RestoreMonsterZones` | `FUN_09e75994` / `FUN_09e759d8` | Copy both players' five monster slots (100 bytes each) to and from a buffer. |

### Exported getters and setters (`duel_api.cpp`)

The engine's export table hands these small accessors to the manager, drawing and AI modules. Each reads or writes one duel-wide word or one field of a player record.

| C++ name | Original | Purpose |
|---|---:|---|
| `GetDuelRequestBuffer` | `FUN_09f622d0` | Returns the address of the duel request buffer used by the networking path. |
| `GetDuelHostArguments` | `FUN_09f62e10` | Copies the four saved host callback arguments to the caller's 16-byte buffer. |
| `GetDuelPlayerRecords` | `FUN_09f622c4` | Returns the base address of the two duel player records. |
| `GetPlayerDuelDeckBuffer` | `FUN_09f622dc` | Returns the selected player's `0x108`-byte duel deck buffer address; the original does not mask the player index. |
| `GetDuelUnknown3830Value` | `FUN_09f623f4` | Reads a 16-bit entry from the array at `0x09F7D51C` using the argument as an index; the data's meaning is not mapped. |
| `GetDuelSetupValue228` | `FUN_09f6240c` | Reads the 32-bit word at setup-data offset `0x228` (`0x09F77AA8`); its meaning is not mapped. |
| `GetTurnPlayer` / `GetPhase` / `GetTurnNumber` | `FUN_09f62600` / `FUN_09f6260c` / `FUN_09f62644` | Whose turn, the phase number, the turn counter (from 0). |
| `IsMainPhase` | `FUN_09f62618` | True in phase 2 or 4 (Main 1 / Main 2). |
| `IsGlobal7D478State3` / `GetGlobal7D47C` | `FUN_09f62650` / `FUN_09f62664` | Two duel-wide words whose meaning is not mapped yet. |
| `GetDuel47DCValue` | `FUN_09f62c1c` | Reads a halfword through the optional pointer at `0x09F7866C`, returning 0 when the pointer is null. |
| `GetDuelGlobal7D4B4` | `FUN_09f62b8c` | Reads the duel global at `0x09F7D4B4`; the US export calls it W624, but its meaning is not mapped. |
| `SetGlobal77880` / `GetGlobal77880` | `FUN_09f62670` / `FUN_09f6267c` | Store/read `0x09F77880` (random seed or setup mode: not settled). |
| `SetLocalPlayer` / `GetLocalPlayer` / `GetLocalOpponent` | `FUN_09f62688` / `FUN_09f62694` / `FUN_09f626a0` | The player shown at the bottom, and the other one. |
| `IsLocalPlayer` / `IsLocalOpponent` | `FUN_09f626b0` / `FUN_09f626c4` | Compare a player with the local player / its opponent. |
| `SetPlayerControlType` | `FUN_09f626dc` | Store a player's controller (the index is not masked, as in the original). |
| `IsHumanControlled` / `IsCpuControlled` / `IsControlType2` / `IsPlayer0ControlType3` | `FUN_09f626f4` / `FUN_09f62714` / `FUN_09f62734` / `FUN_09f62754` | Test a player's controller (0, 1 = CPU, 2; player 0 for 3). |
| `GetLifePoints` / `SetLifePoints` | `FUN_09f627b0` / `FUN_09f627d4` | A player's LP (record +0). |
| `GetHandCount` / `GetDeckCount` / `GetGraveyardCount` / `GetExtraDeckCount` / `GetCount1C` | `FUN_09f6297c` / `FUN_09f629a0` / `FUN_09f629e8` / `FUN_09f629c4` / `FUN_09f62a0c` | Card counts at record +0x0C/+0x10/+0x14/+0x18/+0x1C (+0x1C probably banished). |
| `GetPlayerStateFlag` | `FUN_09f62be4` | Returns one bit (0 or 1) from the player's state-flags word at record +0x11C; masks the player index and bit index as the original does. |
| `GetListedCardId` | `FUN_09f627f8` | Card id of an entry in the 4-byte list at `0x09F7BC58`. |
| `GetZoneCardId` / `GetZoneFaceUp` / `GetZoneDefense` / `GetZoneStateBit5` / `GetZoneLink` | `FUN_09f62a30` / `FUN_09f62ab8` / `FUN_09f62aec` / `FUN_09f62b20` / `FUN_09f62b58` | A zone's card id, +0x08 face up, +0x06 defence, bit 5 of +0x10, word +0x0C. |
| `GetChainRecords` | `FUN_09f62c38` | Returns the address `0x09F781E0`. |
| `GetDuelList2` | `FUN_09f62bd0` | Returns `0x09F790DC`, also used as the duel pick-state header. |

`GetDuelHostArguments` (`FUN_09f62e10`) was verified on `sessao_20261213_172841` through frame 18,000. The replay called it, and `TF_DECOMP_VERIFY=1 TF_DECOMP_VERIFY_ONLY=libduel_eng.GetDuelHostArguments` reported no mismatch or crash while comparing its 16-byte output region.
| `GetDuelSpecialState` | `FUN_09f62c10` | Returns the base address `0x09F77DA0` of the partially mapped `DuelSpecial` state block. |
| `GetDuelZoneCount` | `FUN_09f43664` | Returns the selected pile's count for zone codes `0xB`–`0xF`; other values return whether the corresponding field slot has a nonzero card id. |
| `GetDuelPickLimit` | `FUN_09eb2a80` | Uses the pick-list kind to choose a limit capped by the entry count; kinds below 6 return 0, while kinds `0x26`, `0x47` and `0x48` allow the full list. |
| `GetDuelPickCardAddressByIndex` | `FUN_09eb2b54` | Returns the address of the four-byte pick-list entry at the requested index. |
| `GetCurrentDuelPickCardAddress` | `FUN_09eb2b34` | Returns the card-entry address at the current pick index. |
| `GetCurrentDuelPickZone` | `FUN_09eb2b6c` | Returns the zone byte for the current pick index. |
| `GetDuelPickZoneByIndex` | `FUN_09eb2c34` | Returns the zone byte associated with the pick-list entry at the requested index. |
| `GetDuelPickOrdinalByIndex` | `FUN_09eb2f2c` | Returns the ordinal byte stored alongside a pick-list zone. |
| `SetDuelPickOrdinalByIndex` | `FUN_09eb2ef4` | For indices below 512, updates the ordinal byte of a pick-list location while preserving its zone byte. |
| `RenumberDuelPickOrdinalsAfterRemoval` | `FUN_09eb2f48` | Clears the removed ordinal and decrements higher ordinals across the active pick list. |
| `SelectDuelPickIndexByOrdinal` | `FUN_09eb2fc8` | Sets the current pick index to the first entry with the requested ordinal, or `0xFFFFFFFF` if absent. |
| `GetDuelPickCardAddressByOrdinal` | `FUN_09eb3020` | Returns the card-entry address matching an ordinal, or the one-past-end address if absent. |
| `SetDuelPickIndex` | `FUN_09eb2b28` | Stores the current selected index at offset +8 in the duel pick-state header. |
| `GetDuelPickEntryCount` | `FUN_09eb2b8c` | Returns the number of entries in the active duel pick list. |
| `IsDuelRequestFlagSet` | `FUN_09f62dd0` | Returns 0 for negative indices or indices at least 96; otherwise delegates to the module's request-flag reader. |

Verified 2026-12-13 on the recorded duel `sessao_20261212_204023` (frames 0-7,800, with the mods it was recorded with): `TF_DECOMP_VERIFY=1 TF_DECOMP_VERIFY_ONLY=libduel_eng.` reported no mismatch, and the captures at every 1,000 frames were byte-identical with and without this file's swaps. Reached by that duel: 19 of the 32 (turn player, phase, turn number, LP get/set, the hand/deck/Graveyard/Extra Deck counts, listed card id, local player get/set/opponent, `IsLocalPlayer`, `IsHumanControlled`, `SetPlayerControlType`, `SetGlobal77880`, `GetZoneDefense`, `GetChainRecords`). Not reached yet: `IsMainPhase`, `IsGlobal7D478State3`, `GetGlobal7D47C`, `GetGlobal77880`, `IsLocalOpponent`, `IsCpuControlled`, `IsControlType2`, `IsPlayer0ControlType3`, `GetCount1C`, `GetZoneCardId`, `GetZoneFaceUp`, `GetZoneStateBit5`, `GetZoneLink`.

`GetDuelPlayerRecords` (`FUN_09f622c4`) was added later. Replaying that session did not call it, so this swap remains unverified.

`GetPlayerDuelDeckBuffer` (`FUN_09f622dc`) was added later. A replay through frame 20,000 remained on the Normal Duel versus screen and did not call it, so this swap remains unverified.

`GetDuelSetupValue228` (`FUN_09f6240c`) was added later and has not been reached by a runtime replay, so this swap remains unverified.

`GetDuelUnknown3830Value` (`FUN_09f623f4`) was added later and has not been reached by a runtime replay, so this swap remains unverified.

`GetDuelGlobal7D4B4` (`FUN_09f62b8c`) was added later. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this getter remains unverified.

`GetDuelPickLimit` (`FUN_09eb2a80`) was added later. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this limit remains unverified.

`GetDuelPickZoneByIndex` (`FUN_09eb2c34`) was added later. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this lookup remains unverified.

`GetCurrentDuelPickCardAddress`, `GetCurrentDuelPickZone`, `GetDuelPickOrdinalByIndex`, `SetDuelPickOrdinalByIndex`, `RenumberDuelPickOrdinalsAfterRemoval`, `SelectDuelPickIndexByOrdinal`, and `GetDuelPickCardAddressByOrdinal` were added as one pick-state batch. Replaying `sessao_20261213_172841` through frame 18,000 did not reach these functions, so runtime verification remains pending.

`GetDuelPickCardAddressByIndex` (`FUN_09eb2b54`) was added later. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this address getter remains unverified.

`GetDuelPickEntryCount` (`FUN_09eb2b8c`) was added later. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this getter remains unverified.

`SetDuelPickIndex` (`FUN_09eb2b28`) was added later. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this write remains unverified.

`GetDuelZoneCount` (`FUN_09f43664`) was added later. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this accessor remains unverified.

`GetDuelList2` (`FUN_09f62bd0`) returns the list2 state address. Its contents and runtime use are not yet mapped, so this getter remains unverified until a replay reaches it.
`GetPlayerStateFlag` (`FUN_09f62be4`) reads an indexed bit from the player state-flags word. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this accessor remains unverified at runtime.
`GetDuelSpecialState` (`FUN_09f62c10`) returns the base of the partially mapped special-state block. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so the getter remains unverified at runtime.
`GetDuel47DCValue` (`FUN_09f62c1c`) was verified on `sessao_20261213_172841` through frame 18,000. The replay called it and `TF_DECOMP_VERIFY=1 TF_DECOMP_VERIFY_ONLY=libduel_eng.GetDuel47DCValue` reported no mismatch or crash.
`HasFieldZoneEffectFromSource` (`FUN_09f45878`) was added later. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this effect query remains unverified at runtime.
`FindDeckIndexByUid` (`FUN_09f4a6b8`) searches the deck's compact UID entries. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this lookup remains unverified at runtime.
`FindExtraDeckIndexByUid` (`FUN_09f4a72c`) was added later. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this lookup remains unverified.
`FindGraveyardIndexByUid` (`FUN_09f4a7a0`) was added later. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this lookup remains unverified.

`FindZoneFIndexByUid` (`FUN_09f4a814`) searches the list counted at player-record +0x1C. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this lookup remains unverified.

`FindZoneFIndexByUid` (`FUN_09f4a814`) searches the list counted at player-record +0x1C. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this lookup remains unverified.
`FindHandIndexByUid` (`FUN_09f4a888`) was added later. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this lookup remains unverified.
`CanPayCardCost` (`FUN_09f438d8`) was added later. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this check remains unverified. The US reference describes a 500-LP multiplier; this implementation follows the EU generated instructions, which multiply the active `0x132C` count by 124.
`CountSelectableMonsterZones` (`FUN_09f4e468`) was added later. Replaying `sessao_20261213_172841` through frame 18,000 did not reach it, so this count remains unverified.
`IsDuelRequestFlagSet` (`FUN_09f62dd0`) was added later. It calls the EU module's internal request-flag reader at `0x09F67550` for indices 0–95. Runtime replay verification is pending.

Written from the EU generated code. The names were cross-checked against the US decompilation's export names (thiago-cipitelli/tagforce-decomp, GPL-3.0), used as a reference only: no code was taken from it.

`duel_data.h` names the known parts of a field-card slot and leaves the rest as `unknownNN`. The pick-state header is at `0x09F790DC`; generated accessors place its current index at +8, entry count at +0x0C, card entries at +0x10, and zone/ordinal pairs at +0x810. Effect entries are 8-byte linked-list nodes at `0x09F7C458`, indexed by 16-bit ids; 0 terminates the list. Extend the structures only when the generated code and observed duel state support the field's meaning.

## Coverage

The full recorded Free Duel against Jaden is `sessao_20261012_213918` (50,807 frames; the duel ends at frame 49,909). It exercises the manager, drawing and engine modules together. Function tracing of `libduel_eng` was split to fit the Windows environment-variable limit; the first half completed, while tracing the hottest second-half addresses timed out at frame 19,445. Use the recorded input session as the Oracle, and avoid assuming that partial traces cover the whole duel.

All 25 registered swaps were exercised by this duel. The field/effect queries and restriction check passed `TF_DECOMP_VERIFY=1` through frame 12,000; `GetEffectiveFieldCardId` through frame 5,000; `CardHasAttribute` through frame 12,000; and field-card eligibility/category/count, target, zone and monster-availability queries through frames 6,000 or 12,000. No verify run reported a mismatch. Incremental full-session comparisons kept all 13 captures identical: first with the then-current `libduel_eng` batch skipped, then with each later swap isolated against its generated body. `CountCardEffectEntriesOfKind` exists in the effect-list format but was not called by this session and has not been swapped.

## Builds

The swaps compile into every build (`decomp/libduel_eng/*.cpp`, glob in `tools/build.sh`), including the single build `gen/pkg/TagForceRecomp/TagForceRecomp.exe`; `sh tools/build.sh` also refreshes `TagForceRecomp_bg.exe` next to it, the executable replays use.

The module is not complete: all functions without a C++ swap still run as generated code.

## Latest verification (2026-10-23)

A complete CPU-vs-CPU Free Duel (`python tools/test/tf.py duelo --auto --fim --lento`) with `TF_DECOMP_VERIFY=1 TF_DECOMP_VERIFY_ONLY=libduel_eng.` ran to the end with no mismatch and no crash. `CopyGuestWord`, `GuestWordsEqual`, `PlayerStateBit1`, `IsGlobal7D4A8State6`, `SaveMonsterZones` and `RestoreMonsterZones` were exercised. `IsGlobal7D4C8SetAndState11`, `IsRecordBitDiffersAndState5`, `CurrentListItemAddress` and `IsCursorAtListEnd` were not reached by that duel and stay unverified. Comparing end results of swaps-on and swaps-off duels is not valid in this setup: two swaps-off runs with the same seed ended differently.
