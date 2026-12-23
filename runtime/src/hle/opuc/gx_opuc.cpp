// OPUC-only GX HLE: SDK GX paths OPUC uses that upstream (MKWii) never exercised.
#include "hle_stubs.h"
#include "abi_bridge.h"
#include "memory.h"
#include "ppc_runtime.h"
#include "runtime_log.h"
#include "hle/gx/gx_internal.h"

#include <dolphin/gx/GXManage.h>

#include <cstdlib>

extern "C" void GX__FinishInterruptHandler_8016ed94();
extern "C" void OS_HLE_YieldToReadyPeers(CpuContext* ctx);

namespace {
// GXSetDrawDoneCallback (802A107C) stores the callback here (r13-0x51dc); GX worker batch 2026-11-22.
const uint32_t kGxDrawDoneCallbackAddr = MKW_GADDR(806981C4);
}

// GXSetDrawDone (802a0df8): the SDK writes BP 0x45000002 and returns; the GPU's PE "finish" interrupt later runs
// __GXFinishInterruptHandler, which sets the draw-done flag and calls the draw-done callback. OPUC's frame loop
// depends on that callback: ALSystemGC::InitGraphicsAndHandlers (803fc96c) registers 803fbfe8, which swaps the XFB
// (VISetNextFrameBuffer / VISetBlack(0) / VIFlush) and sets the byte r13-0x6400 (0x80696F78) that
// ALEngine::RunFrame (803fce04) spins on with OSSleepTicks(1). No PE interrupt is emulated, so the HLE drains the GX
// work (aurora GXDrawDone) and runs what the interrupt would, synchronously.
extern "C" void GXSetDrawDone_OPUC(CpuContext* ctx) {
    GX_SYNC_INLINE();
    try { Memory::Write8(kGxDrawDoneFlagAddr, 0); } catch (...) {}
    GXDrawDone();
    GX__FinishInterruptHandler_8016ed94();
    uint32_t callback = 0;
    try { callback = Memory::Read32(kGxDrawDoneCallbackAddr); } catch (...) {}
    if (callback != 0) {
        InvokeIndirectCpu(callback, ctx);
    }
    // Once-per-frame preemption point (OS_HLE_YieldToReadyPeers): gives ready threads of the same priority the turn the
    // console's sound-thread interrupts would. OPUC_HLE_FRAME_YIELD=0 turns it off.
    static const bool frameYield = [] { const char* e = std::getenv("OPUC_HLE_FRAME_YIELD"); return !(e && e[0] == '0'); }();
    if (frameYield) OS_HLE_YieldToReadyPeers(ctx);
}
PPC_NATIVE_OVERRIDE_VOID(802A0DF8, GXSetDrawDone_OPUC, (CpuContext* ctx), (ctx));
