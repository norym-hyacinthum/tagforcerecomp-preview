/* Card-picture and duel-engine resource setup used by libduel_draw. */
#include "../common/swap.h"
#include "../common/ehsys.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

constexpr uint32_t kCardEntries = 0x09B8CDF0;
constexpr uint32_t kLargeCardCache = 0x09B8EAB8;
constexpr uint32_t kMediumCardCache = 0x09B8EABC;
constexpr uint32_t kCardPictureLookup = 0xF96953BE; /* inferred CIP image lookup NID */
constexpr uint32_t kOpenSecondCardCache = 0x47719795; /* inferred second CIP cache opener NID */
constexpr uint32_t kFindArchiveEntry = 0xC6C15111; /* inferred archive-entry finder NID */
constexpr uint32_t kRegisterArchive = 0x4B0DABFA;
constexpr uint32_t kLoadAndStartModule = 0x430506CF; /* inferred modmgr_load_and_start NID */
constexpr uint32_t kStopModule = 0xD1FF982A;
constexpr uint32_t kUnloadModule = 0x2E0911AA;
constexpr uint32_t kFlushDataCache = 0xB435DEC5;
constexpr uint32_t kCardPictureBuffer = 0x09B8EAC0;
constexpr uint32_t kSecondPictureBuffer = 0x09D60AC0;
constexpr uint32_t kCardPictureBytes = 0x1D2000;
constexpr uint32_t kSecondPictureBytes = 0xEC000;
constexpr uint32_t kModuleId = 0x09E4CAE8;

struct CardEntry { uint32_t id; uint32_t unknown04, unknown08, unknown0C; };
struct VoiceRequest {
    uint8_t unknown00[8];
    uint32_t archiveBuffer;
    uint8_t unknown0C[16];
    uint32_t pendingSize;
};

void swap_GetLargeCardCache(SwapCtx &x) { x.ret(x.at<uint32_t>(kLargeCardCache)); }
SwapReg reg_GetLargeCardCache({"libduel_draw.GetLargeCardCache", MODULE, offsetOf(0x09A15A38), swap_GetLargeCardCache, true});

static void cardPictureReady(SwapCtx &x, uint32_t cacheAddress) {
    const uint32_t index = x.arg(0);
    const CardEntry &entry = x.at<CardEntry>(kCardEntries + index * sizeof(CardEntry));
    if (!entry.id) { x.ret(1); return; }
    const uint32_t cardId = entry.id;
    const uint32_t variant = x.callNid(ehsys::nid::CardPictureVariant, cardId & 0xFFFF);
    GuestStack output(x, 4);
    const uint32_t image = x.callNid(kCardPictureLookup, output.addr(), x.at<uint32_t>(cacheAddress), cardId, variant, 0);
    x.ret(image != output.addr());
}
static void swap_IsMediumCardPictureReady(SwapCtx &x) { cardPictureReady(x, kMediumCardCache); }
SwapReg reg_IsMediumCardPictureReady({"libduel_draw.IsMediumCardPictureReady", MODULE, offsetOf(0x09A16534), swap_IsMediumCardPictureReady, true});
static void swap_IsLargeCardPictureReady(SwapCtx &x) { cardPictureReady(x, kLargeCardCache); }
SwapReg reg_IsLargeCardPictureReady({"libduel_draw.IsLargeCardPictureReady", MODULE, offsetOf(0x09A165A8), swap_IsLargeCardPictureReady, true});

static void swap_InitCardPictureCaches(SwapCtx &x) {
    x.callNid(ehsys::nid::MemSet, 0x09B8CDF0, 0, 0x2BFCE0);
    const uint32_t first = x.callNid(ehsys::nid::OpenCardPictureCache, kCardPictureBuffer, kCardPictureBytes, 0);
    x.at<uint32_t>(kLargeCardCache) = first;
    const uint32_t second = x.callNid(kOpenSecondCardCache, kSecondPictureBuffer, kSecondPictureBytes, 0);
    x.at<uint32_t>(kMediumCardCache) = second;
}
SwapReg reg_InitCardPictureCaches({"libduel_draw.InitCardPictureCaches", MODULE, offsetOf(0x09A166E8), swap_InitCardPictureCaches});

static void swap_MountCutinVoiceArchive(SwapCtx &x) {
    const uint32_t requestAddress = x.arg(0);
    const int32_t size = (int32_t)x.arg(1);
    if (size <= 0) { x.ret(0); return; }
    const uint32_t buffer = x.at<VoiceRequest>(requestAddress).archiveBuffer;
    const uint32_t path = x.moved(0x09A84718, 0x09A15300);
    const uint32_t entry = x.callNid(kFindArchiveEntry, buffer, path, 0);
    x.callNid(kRegisterArchive, 0, entry);
    x.at<VoiceRequest>(requestAddress).pendingSize = 0;
    x.ret(1);
}
SwapReg reg_MountCutinVoiceArchive({"libduel_draw.MountCutinVoiceArchive", MODULE, offsetOf(0x09A16F14), swap_MountCutinVoiceArchive});

static void swap_LoadDuelDrawEngine(SwapCtx &x) {
    x.callNid(kFlushDataCache);
    const uint32_t path = x.moved(0x09A84798, 0x09A15300);
    x.at<uint32_t>(kModuleId) = x.callNid(kLoadAndStartModule, 2, path);
}
SwapReg reg_LoadDuelDrawEngine({"libduel_draw.LoadDuelDrawEngine", MODULE, offsetOf(0x09A17A40), swap_LoadDuelDrawEngine});

static void swap_UnloadDuelDrawEngine(SwapCtx &x) {
    const uint32_t moduleId = x.at<uint32_t>(kModuleId);
    GuestStack status(x, 4);
    x.callNid(kStopModule, moduleId, 0, 0, status.addr(), 0);
    x.callNid(kUnloadModule, moduleId);
    x.at<uint32_t>(kModuleId) = 0xFFFFFFFF;
}
SwapReg reg_UnloadDuelDrawEngine({"libduel_draw.UnloadDuelDrawEngine", MODULE, offsetOf(0x09A17A7C), swap_UnloadDuelDrawEngine});

}  // namespace



