#!/usr/bin/env python3
"""Export the memory addresses an external client (Archipelago) needs, as JSON.

Reads the linked ELF symbol table and emits the client interface block plus the
AP data block (with computed sub-field addresses). Run as part of the build so
the addresses stay in sync with the ROM.
"""
import json
import subprocess
import sys

CROSS = "mips-linux-gnu-"


def get_symbols(elf):
    out = subprocess.check_output([CROSS + "nm", elf]).decode()
    syms = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3:
            syms[parts[2]] = int(parts[0], 16)
    return syms


EXPANSION_VRAM = 0x80400000


def main():
    in_elf, out_json = sys.argv[1], sys.argv[2]
    s = get_symbols(in_elf)
    ap = s["gApData"]

    # ROM file offset of an expansion symbol (the .expansion LMA starts the
    # blob at EXPANSION_VRAM), so the patcher can write into the ROM image.
    exp_rom_start = s["expansion_ROM_START"]

    def rom_off(vaddr):
        return exp_rom_start + (vaddr - EXPANSION_VRAM)

    # Main save struct: D_800C21B0_5F050 = (&D_800C21B8_5F058 + 0xF) & ~0xF.
    save_base = (s["D_800C21B8_5F058"] + 0xF) & ~0xF
    save = {
        "savePtr": (s["D_800C21B0_5F050"], "ptr", "r",
                    "pointer to the save struct (deref for base; == saveBase)"),
        "saveBase": (save_base, "UnkBigBoy", "r",
                     "main save struct base; full layout in src/more_funcs/more_funcs.h"),
        "rank": (save_base + 0x64, "u32", "r", "current rank = (value >> 29) & 7"),
        "reportScores": (save_base + 0x6C, "s32[69]", "rw",
                         "best PKMN Report score per species slot"),
        "registeredPhotos": (save_base + 0x180, "PhotoData[69]", "rw",
                             "registered photo per species slot (stride 0x3A0); registered if s32 at +0x04 != -1"),
    }

    symbols = {
        "gLevelID": (s["gLevelID"], "s32", "r", "Most recently entered level (defaults to -1)"),
        "gExpansionMagic": (s["gExpansionMagic"], "u32", "r",
                            "0x534E4150 'SNAP' in ROM, becomes 0x4F4B4159 'OKAY' once loaded"),
        "gMaxFilm": (s["gMaxFilm"], "s32", "rw", "film cap (below 60)"),
        "gCanUseOverride": (s["gCanUseOverride"], "s32", "rw", "!=0: all items usable"),
        "gCanUseMask": (s["gCanUseMask"], "u32", "rw",
                        "bit0=apple, 1=pester, 2=flute, 3=dash, 4=sign detector, 5=L to stop, 6=technique scoring, 7=multiple scoring, 8=multiple scoring w/o technique (used when gCanUseOverride==0)"),
        "gCanUsePerLevelMask": (s["gCanUsePerLevelMask"], "u32[7]", "rw",
                        "[0]=Beach, [1]=Tunnel, [2]=Volcano, [3]=River, [4]=Cave, [5]=Valley, [6]=Rainbow. Bits within each u32 are the same as gCanUseMask. gCanUseMask takes priority."),
        "gCourseOverride": (s["gCourseOverride"], "s32", "rw", "!=0: all courses unlocked"),
        "gCourseUnlockMask": (s["gCourseUnlockMask"], "u32", "rw",
                              "bit0=Beach, 1=Tunnel, 2=Volcano, 3=River, 4=Cave, 5=Valley, 6=Rainbow (used when gCourseOverride==0)"),
        "gDialogRequestFlags": (s["gDialogRequestFlags"], "u32", "rw", "Dialog flags: bit0=Cloud, 1=Apple, 2=Pester, 3=Flute, 4=6 Pokemon, 5=22 Pokemon, 6=40 Pokemon, 7=Credits"),
        "gDialogPlayedFlags": (s["gDialogPlayedFlags"], "u32", "rw", "Dialog flags: bit0=Cloud, 1=Apple, 2=Pester, 3=Flute, 4=6 Pokemon, 5=22 Pokemon, 6=40 Pokemon, 7=Credits"),
        "gCameraInversionRequest": (s["gCameraInversionRequest"], "u32", "rw", "bit0: 0=inverted, 1=normal; Set bit 1 to request a change; Bit 2 is set to acknowledge a change"),
        
        "gPokemonPicCount": (s["gPokemonPicCount"], "u32", "rw", "The number of Pokemon Pictures found in the multiworld"),
        "gSignPicCount": (s["gSignPicCount"], "u32", "rw", "The number of Sign Pictures found in the multiworld"),
        "gReportCount": (s["gReportCount"], "u32", "rw", "The Report Count recorded by the multiworld"),
        "gReportScore": (s["gReportScore"], "u32", "rw", "The Report Score recorded by the multiworld"),
        
        "gPokemonPicGoal": (s["gPokemonPicGoal"], "u32", "rw", "The number of Pokemon Pictures required to unlock Rainbow Cloud"),
        "gSignPicGoal": (s["gSignPicGoal"], "u32", "rw", "The number of Sign Pictures required to unlock Rainbow Cloud"),
        "gReportCountGoal": (s["gReportCountGoal"], "u32", "rw", "The Report Count required to unlock Rainbow Cloud"),
        "gReportScoreGoal": (s["gReportScoreGoal"], "u32", "rw", "The Report Score required to unlock Rainbow Cloud"),

        "gRestoreSlot": (s["gRestoreSlot"], "s32", "rw", "The slot to restore the photo/score data to"),
        "gRestoreScore": (s["gRestoreScore"], "u32", "rw", "The score to restore"),
        "gRestoreData": (s["gRestoreData"], "u8[928]", "rw", "The data to restore"),
        
        "apMagic": (ap + 0x00, "u32", "r", "0x53414431 'SAD1' when the AP block is valid"),
        "apChecksum": (ap + 0x04, "u32", "r", "checksum over speciesScores"),
        "speciesScores": (ap + 0x08, "s16[73][8]", "r",
                          "[slot][0=special score, 1=special pose flags, 2=last regular pose id, 3=size, 4=technique, 5=samePkmn, 6=poseFlags, 7=totalScore]; slot=getSpeciesSlot(pokemonID, levelID)"),
        "signsFound": (ap + 0x08 + 73 * 2 * 8, "u8[6]", "r", "[beach, tunnel, volcano, river, cave, valley]"),
        "secretExits": (ap + 0x08 + 73 * 2 * 8 + 6, "u8", "r", "Bit flags for secret exits taken. bit1=Tunnel,3=River,5=Valley"),
        "photosWritten": (s["photosWritten"], "u32", "r", "number of photos on the last scored roll"),
        "photoRollCount": (s["photoRollCount"], "u32", "rw",
                           "incremented when camera check finishes scoring a roll; the client writes 0 after logging it"),
        "rawPhotoScores": (s["rawPhotoScores"], "ApRawPhotoScore[61]", "r",
                           "[roll index][0=frame (u16), 1=species slot + 1 (0 = none), 2=special pose id, 3=size, 4=pose id, 5=pose score, 6=good technique, 7=same pkmn, 8=total, 9=level id]; scored as if every scoring unlock were owned; [60] is scratch"),
        "runEvents": (s["runEvents"], "u16[256][2]", "r",
                      "[event][0=frame since course start, 1=type: 0=food, 1=flute, 2=pester, 3=dash on, 4=dash off]"),
        "runEventCount": (s["runEventCount"], "u32", "r", "number of runEvents recorded this course (max 256)"),
    }

    # Identifiers: `rom_offset` is the z64 write offset, `addr` the RAM read addr.
    idents = {
        "auth": (s["gApAuth"], rom_off(s["gApAuth"]), 16, "u8[16]",
                 "per-seed auth token; client connects with base64(token)"),
    }

    data = {
        "meta": {
            "endian": "big",
            "addressing": "KSEG0 virtual; physical RDRAM = addr & 0x1FFFFFFF",
            "requires": "8MB Expansion Pak",
        },
        "symbols": {
            name: {"addr": "0x%08X" % addr, "type": t, "access": acc, "desc": desc}
            for name, (addr, t, acc, desc) in symbols.items()
        },
        "idents": {
            name: {"addr": "0x%08X" % addr, "rom_offset": "0x%08X" % off,
                   "len": ln, "type": t, "access": "rw", "desc": desc}
            for name, (addr, off, ln, t, desc) in idents.items()
        },
        "save": {
            name: {"addr": "0x%08X" % addr, "type": t, "access": acc, "desc": desc}
            for name, (addr, t, acc, desc) in save.items()
        },
    }

    with open(out_json, "w") as f:
        json.dump(data, f, indent=2)
        f.write("\n")
    print(f"wrote {out_json}")


if __name__ == "__main__":
    main()
