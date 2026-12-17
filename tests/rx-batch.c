// SPDX-License-Identifier: GPL-2.0-only
/* Exercise the deferred handler and RX drain with a simulated DMA FIFO.
 * Zero-length frames take the short-header drop path after refill. */
#include <assert.h>
#include <string.h>
#include "open/core/core.h"
#include <bcm4360/dma.h>
#include <bcm4360/phy_api.h>

static void *packets[128];
static u32 regs[256], left, freed, refills, restores, checks, fatal;

void *bcm4360_dma_rx(struct bcm4360_dma *di) { return left ? &packets[--left] : NULL; }
bool bcm4360_dma_rxfill(struct bcm4360_dma *di) { refills++; return false; }
void *osl_pktnext(void *o, void *p) { return *(void **)p; }
void osl_pktsetnext(void *p, void *next) { *(void **)p = next; }
void osl_pktfree(void *o, void *p, bool send)
{
	assert(p == &packets[127 - freed] && !*(void **)p);
	freed++;
}
u8 *osl_pktdata(void *o, void *p) { return NULL; }
u32 osl_pktlen(void *o, void *p) { return 0; }
void *osl_memset(void *d, int v, size_t n) { return memset(d, v, n); }
u32 osl_readl(volatile u32 *r)
{
	if (r == &regs[0x120 / 4])
		checks++;
	return *r;
}
void core_intrsrestore(struct bcm4360_core *c, u32 mask) { restores++; }
void bcm4360_plat_fatal(void *p) { fatal++; }
void bcm4360_plat_note(void *p, const char *s, u32 v) {}
void bcm4360_plat_debug(void *p, const char *s, u32 v) {}

void osl_writel(u32 v, volatile u32 *r) { assert(0); }
u32 osl_pci_read_config(void *o, u32 off, u32 n) { assert(0); }
void osl_pktsetlen(void *o, void *p, u32 n) { assert(0); }
u8 *osl_pktpull(void *o, void *p, int n) { assert(0); }
void bcm4360_phy_rssi_compute(struct bcm4360_phy *p, void *h) { assert(0); }
void bcm4360_phy_noise_sample_intr(struct bcm4360_phy *p) { assert(0); }
void bcm4360_plat_rx(void *p, void *b, const struct bcm4360_rxstatus *s) { assert(0); }
void core_ps_beacon(struct bcm4360_core *c, const u8 *f, u32 l, u8 r, u8 e, u8 v) { assert(0); }
void core_btc_predictor(struct bcm4360_core *c) { assert(0); }
bool core_radio_poll_hw(struct bcm4360_core *c) { assert(0); }
u32 core_intrsoff(struct bcm4360_core *c) { assert(0); }
bool core_txstatus_run(struct bcm4360_core *c, u32 b, bool *f) { assert(0); }

static void burst(u32 n, u32 bound, u32 budget, bool unplug)
{
	u64 wlc[WLC_SIZE / 8] = {}, hw[128] = {};
	struct bcm4360_hw card = { .d11 = regs };
	struct bcm4360_core c = { .up = true, .wlc = wlc, .hw = &card, .rx_bound = bound };
	struct bcm4360_work_stats w;
	u32 limit = budget && budget < bound ? budget : bound;
	u32 passes = n / limit + 1;

	CORE_WLC_HW(&c) = hw;
	FIELD(hw, HW_DI(0), void *) = packets;
	FIELD(hw, HW_INTSTATUS, u32) = 0x8000;
	FIELD(hw, 0x186, u8) = 1;
	regs[0x120 / 4] = 0x400;
	left = n;
	freed = 128 - n;
	refills = restores = checks = fatal = 0;
	while (bcm4360_core_dpc(&c, budget)) {
		assert(!restores && refills < passes);
		if (unplug)
			regs[0x120 / 4] = ~0U;
	}
	if (unplug) {
		assert(fatal == 1 && !restores && refills == 1);
		return;
	}
	bcm4360_core_work_stats(&c, &w);
	assert(!fatal && restores == 1 && checks == passes && refills == passes);
	assert(!left && freed == 128 && w.rx_taken == n && w.rx_polls == passes);
	assert(w.rx_empty == !(n % limit) && w.rx_full == passes - 1);
	assert(w.rx_over32 == (limit > 32 ? n / limit + (n % limit > 32) : 0));
}

int main(void)
{
	for (u32 n = 0; n <= 128; n++) {
		burst(n, 32, 64, false);
		burst(n, 64, 64, false);
		burst(n, 64, 16, false);
		burst(n, 64, 0, false);
	}
	burst(80, 64, 64, true);
	return 0;
}
