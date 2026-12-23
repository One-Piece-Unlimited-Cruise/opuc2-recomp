// OPUC registrations for the deferred DVD read completions of hle/storage/dvd.cpp. The SDK's own functions stay
// translated; the wrappers deliver or cancel queued completions first. Addresses are this game's (projects/ MAP.txt), so they
// live here, where tools/rebind-runtime.mjs does not rewrite them.
#include "abi_bridge.h"
#include "guest_function_imports.h"
#include "hle_stubs.h"
#include "guest_abi/cpu_context.h"

extern "C" void DVD_HLE_DrainCompletions();
extern "C" bool DVD_HLE_CancelPending(uint32_t block, uint32_t cancelCallback);

// The polls of a loader that waits without a callback: deliver what is queued, then answer.
extern "C" void OpucDvd_GetDriveStatus(CpuContext* ctx) {
    const uint32_t block = ctx->gpr[3], lr = ctx->lr;  // a delivered callback clobbers both
    DVD_HLE_DrainCompletions();
    ctx->gpr[3] = block; ctx->lr = lr;
    GuestFunctions::NextTranslation(MKW_GADDR(8028C27C))(ctx);
}
REGISTER_NATIVE_WRAPPER_AS(0x8028C27C, OpucDvd_GetDriveStatus, "OpucDvd_GetDriveStatus");

extern "C" void OpucDvd_GetCommandBlockStatus(CpuContext* ctx) {
    const uint32_t block = ctx->gpr[3], lr = ctx->lr;  // a delivered callback clobbers both
    DVD_HLE_DrainCompletions();
    ctx->gpr[3] = block; ctx->lr = lr;
    GuestFunctions::NextTranslation(MKW_GADDR(8028C1B4))(ctx);
}
REGISTER_NATIVE_WRAPPER_AS(0x8028C1B4, OpucDvd_GetCommandBlockStatus, "OpucDvd_GetCommandBlockStatus");

extern "C" void OpucDvd_Cancel(CpuContext* ctx) {
    if (DVD_HLE_CancelPending(ctx->gpr[3], 0)) { ctx->gpr[3] = 0; return; }
    GuestFunctions::NextTranslation(MKW_GADDR(8028C6DC))(ctx);
}
REGISTER_NATIVE_WRAPPER_AS(0x8028C6DC, OpucDvd_Cancel, "OpucDvd_Cancel");

extern "C" void OpucDvd_CancelAsync(CpuContext* ctx) {
    if (DVD_HLE_CancelPending(ctx->gpr[3], ctx->gpr[4])) { ctx->gpr[3] = 1; return; }
    GuestFunctions::NextTranslation(MKW_GADDR(8028C378))(ctx);
}
REGISTER_NATIVE_WRAPPER_AS(0x8028C378, OpucDvd_CancelAsync, "OpucDvd_CancelAsync");
