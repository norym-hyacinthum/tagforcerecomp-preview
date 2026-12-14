/* Return the address of a four-byte pick-list entry at the requested index. */
#include "duel_data.h"

#define MODULE "libduel_eng"

namespace {
using namespace duel_eng;

void swap_GetDuelPickCardAddressByIndex(SwapCtx &x) {
    x.ret(kDuelPickCardEntries + x.arg(0) * 4u);
}
SwapReg reg_GetDuelPickCardAddressByIndex({"libduel_eng.GetDuelPickCardAddressByIndex", MODULE, fn::GetDuelPickCardAddressByIndex, swap_GetDuelPickCardAddressByIndex, true});

/* FUN_09eb2c34(index): zone code stored in that pick-list entry's location pair. */
void swap_GetDuelPickZoneByIndex(SwapCtx &x) {
    x.ret(x.at<uint8_t>(kDuelPickLocations + x.arg(0) * 2u));
}
SwapReg reg_GetDuelPickZoneByIndex({"libduel_eng.GetDuelPickZoneByIndex", MODULE, fn::GetDuelPickZoneByIndex, swap_GetDuelPickZoneByIndex, true});

void swap_GetCurrentDuelPickCardAddress(SwapCtx &x) {
    const uint32_t index = x.at<DuelPickStateHeader>(kDuelPickStateHeader).currentIndex;
    x.ret(kDuelPickCardEntries + index * 4u);
}
SwapReg reg_GetCurrentDuelPickCardAddress({"libduel_eng.GetCurrentDuelPickCardAddress", MODULE, fn::GetCurrentDuelPickCardAddress, swap_GetCurrentDuelPickCardAddress, true});

void swap_GetCurrentDuelPickZone(SwapCtx &x) {
    const uint32_t index = x.at<DuelPickStateHeader>(kDuelPickStateHeader).currentIndex;
    x.ret(x.at<uint8_t>(kDuelPickLocations + index * 2u));
}
SwapReg reg_GetCurrentDuelPickZone({"libduel_eng.GetCurrentDuelPickZone", MODULE, fn::GetCurrentDuelPickZone, swap_GetCurrentDuelPickZone, true});

void swap_GetDuelPickOrdinalByIndex(SwapCtx &x) {
    const uint32_t address = kDuelPickLocations + x.arg(0) * 2u;
    x.ret(x.at<uint16_t>(address) >> 8);
}
SwapReg reg_GetDuelPickOrdinalByIndex({"libduel_eng.GetDuelPickOrdinalByIndex", MODULE, fn::GetDuelPickOrdinalByIndex, swap_GetDuelPickOrdinalByIndex, true});

/* FUN_09eb2ef4(index, ordinal): replace the high byte while preserving the entry's zone byte. */
void swap_SetDuelPickOrdinalByIndex(SwapCtx &x) {
    const int32_t index = (int32_t)x.arg(0);
    if (index >= 0x200) return;
    const uint32_t address = kDuelPickLocations + x.arg(0) * 2u;
    const uint32_t zone = x.at<uint8_t>(address);
    x.at<uint16_t>(address) = (uint16_t)(zone | ((x.arg(1) & 0xFFu) << 8));
}
void pickOrdinalRegions(SwapCtx &x, Regions &out) {
    if ((int32_t)x.arg(0) < 0x200) out.push_back({kDuelPickLocations + x.arg(0) * 2u, 2});
}
SwapReg reg_SetDuelPickOrdinalByIndex({"libduel_eng.SetDuelPickOrdinalByIndex", MODULE, fn::SetDuelPickOrdinalByIndex, swap_SetDuelPickOrdinalByIndex, false, pickOrdinalRegions});

void swap_SetDuelPickIndex(SwapCtx &x) {
    x.at<uint32_t>(kDuelPickCurrentIndex) = x.arg(0);
}
void pickIndexRegions(SwapCtx &, Regions &out) { out.push_back({kDuelPickCurrentIndex, 4}); }
SwapReg reg_SetDuelPickIndex({"libduel_eng.SetDuelPickIndex", MODULE, fn::SetDuelPickIndex, swap_SetDuelPickIndex, false, pickIndexRegions});

/* FUN_09eb2b8c(): number of entries in the active duel pick list. */
void swap_GetDuelPickEntryCount(SwapCtx &x) {
    x.ret(x.at<DuelPickStateHeader>(kDuelPickStateHeader).count);
}
SwapReg reg_GetDuelPickEntryCount({"libduel_eng.GetDuelPickEntryCount", MODULE, fn::GetDuelPickEntryCount, swap_GetDuelPickEntryCount, true});

void swap_RenumberDuelPickOrdinalsAfterRemoval(SwapCtx &x) {
    const uint32_t removedOrdinal = x.arg(0);
    const uint32_t count = x.at<DuelPickStateHeader>(kDuelPickStateHeader).count;
    for (uint32_t index = 0; index < count; ++index) {
        const uint32_t address = kDuelPickLocations + index * 2u;
        const uint32_t ordinal = x.at<uint16_t>(address) >> 8;
        if (ordinal == removedOrdinal && index < kDuelPickEntriesCapacity) {
            const uint32_t zone = x.at<uint8_t>(address);
            x.at<uint16_t>(address) = (uint16_t)zone;
        } else if ((int32_t)removedOrdinal < (int32_t)ordinal && index < kDuelPickEntriesCapacity) {
            const uint32_t newOrdinal = ordinal - 1u;
            const uint32_t zone = x.at<uint8_t>(address);
            x.at<uint16_t>(address) = (uint16_t)(zone | (newOrdinal << 8));
        }
    }
}
void renumberDuelPickOrdinalRegions(SwapCtx &x, Regions &out) {
    const uint32_t count = x.at<DuelPickStateHeader>(kDuelPickStateHeader).count;
    const uint32_t writtenEntries = count < kDuelPickEntriesCapacity ? count : kDuelPickEntriesCapacity;
    if (writtenEntries != 0) out.push_back({kDuelPickLocations, writtenEntries * 2u});
}
SwapReg reg_RenumberDuelPickOrdinalsAfterRemoval({"libduel_eng.RenumberDuelPickOrdinalsAfterRemoval", MODULE, fn::RenumberDuelPickOrdinalsAfterRemoval, swap_RenumberDuelPickOrdinalsAfterRemoval, false, renumberDuelPickOrdinalRegions});

void swap_SelectDuelPickIndexByOrdinal(SwapCtx &x) {
    const uint32_t ordinal = x.arg(0);
    auto &header = x.at<DuelPickStateHeader>(kDuelPickStateHeader);
    for (uint32_t index = 0; index < header.count; ++index) {
        const uint32_t address = kDuelPickLocations + index * 2u;
        if ((x.at<uint16_t>(address) >> 8) == ordinal) {
            header.currentIndex = index;
            return;
        }
    }
    header.currentIndex = 0xFFFFFFFFu;
}
void selectDuelPickIndexByOrdinalRegions(SwapCtx &, Regions &out) {
    out.push_back({kDuelPickCurrentIndex, 4});
}
SwapReg reg_SelectDuelPickIndexByOrdinal({"libduel_eng.SelectDuelPickIndexByOrdinal", MODULE, fn::SelectDuelPickIndexByOrdinal, swap_SelectDuelPickIndexByOrdinal, false, selectDuelPickIndexByOrdinalRegions});

void swap_GetDuelPickCardAddressByOrdinal(SwapCtx &x) {
    const uint32_t ordinal = x.arg(0);
    const uint32_t count = x.at<DuelPickStateHeader>(kDuelPickStateHeader).count;
    uint32_t index = 0;
    for (; index < count; ++index) {
        const uint32_t address = kDuelPickLocations + index * 2u;
        if ((x.at<uint16_t>(address) >> 8) == ordinal) break;
    }
    x.ret(kDuelPickCardEntries + index * 4u);
}
SwapReg reg_GetDuelPickCardAddressByOrdinal({"libduel_eng.GetDuelPickCardAddressByOrdinal", MODULE, fn::GetDuelPickCardAddressByOrdinal, swap_GetDuelPickCardAddressByOrdinal, true});
}
