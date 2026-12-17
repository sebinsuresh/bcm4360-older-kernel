# BCM4360 open driver throughput experiments

The original open driver advertised VHT maximum receive A-MPDU exponent zero. This allows only 8191 bytes per aggregate. The HT field already allowed 65535 bytes. The VHT field concerns a group of frames, separate from the length of an individual MPDU.

The new read-only module parameter `rx_exp` selects the advertised VHT exponent at load time. The limit is 2^(13 + exponent) minus one bytes. The default is unchanged. `extra_rx=1` independently changes the initial posted DMA receive buffer count from 32 to 96, keeping the 256-entry ring. Default is off.

The initial candidate was **rx_exp=3 extra_rx=0**. These are parameters to the open module, not to wl. Set them when loading bcm4360_open with its firmware available. Reloading disconnects the network. Use local access. Check the active values in /sys/module/bcm4360_open/parameters/ and the VHT capability with iw. The limit does not measure the actual size chosen by the AP.

## Initial screening

Both endpoints used Wi-Fi on 5 GHz with 80 MHz channels. Three 10-second trials per setting sent six simultaneous uncapped TCP streams from the other computer to the receiver. Client/server socket timeouts were 7/9 seconds. Rates use decimal Mbps and monotonic elapsed time through the final receiver acknowledgements. Each stream's completed byte count was independently checked against the receiver log. A dash is a timeout, excluded from rates and counted as a failure.

| VHT exponent | Posted buffers | Trial Mbps | Missed pings |
|---|---:|---|---:|
| 0 (original open) | 32 | 77.0, 88.4, — | 0/29 |
| 1 | 32 | —, 160.7, 154.8 | 0/28 |
| 2 | 32 | 168.6, 188.1, 190.8 | 1/30 |
| 3 | 32 | 209.4, 233.0, 226.2 | 1/30 |
| 3 | 96 | 219.9, 194.3, 186.9 | 1/30 |

The initial baseline coincided with thermal management activity. This sequential screen cannot separate changes in airtime and host load from driver effects. Extra buffers showed no benefit here. Recheck against the original module after cooling. No claim of stability on other hardware or long transfers.

## First validation and baseline recheck

Reloading exponent 3 with 32 posted buffers gave 216.5, 200.9 and 200.5 Mbps over three 30-second transfers. All six streams matched receiver counts in each run. Three of 90 pings missed their one-second deadlines. The largest sampling interval was 1.033 s. A build ran during part of the validation, so host load was not identical.

After restoring the original open driver the three 10-second results were 113.2, 118.4 and 127.7 Mbps with 2/31 pings missed. The median for the 10-second exponent 3 screen was 91% higher than that recheck. These observations need longer validation and do not establish a speed advantage over the separate patched wl workaround.

## Follow-up trials

The original six 45-second workloads on the 65535-byte setting with 32 posted buffers completed without a TCP error or loss of carrier. Receiver totals matched all sender counts. Eight of 270 pings timed out. The largest sample interval was 1.021 s. Means below use three trials per case. The three drivers were tested at different times and wl used power saving. This is a comparison of observed results, not a controlled estimate of the driver's effect.

| Driver setting | Sustained Mbps | Short connections Mbps |
|---|---|---|
| Original | 100.0 | 90.7 |
| Exponent 3 | 216.4 | 147.6 |
| Earlier patched wl with VHT off | 198.1 | 168.3 |

Separate experimental builds explored other settings. Those changes are excluded from the recommended build.

* 128 KiB with 96 posted buffers and 4 microsecond minimum spacing reached a 206.9 Mbps median. One of three attempts at the same limit with 8 microsecond spacing timed out. The 64 KiB controls before and after had medians of 191.7 and 180.1 Mbps with 3 and 4 missed pings respectively. Both controls exceeded the screen's ping-loss threshold, so the 128 KiB result needs replication.
* With RX exponent 3, limiting TX aggregates to 8 or 16 frames produced medians of 144.9 and 185.0 Mbps. Median LAN ping times among replies were 322 and 244 ms. With default TX limits they were 124.5 and 184 ms in the two control batches. One control stream timed out. Disabling TX aggregation caused repeated connectivity failures and invoked recovery. Do not assume short trial success guarantees reliability.

The recommended experimental configuration remains rx_exp=3 extra_rx=0 with normal TX aggregation. The driver defaults remain unchanged. Reproduce with a local LAN sender, log partial failures and ping deadlines separately, and verify the actual module parameters for each trial.

## Load sensitivity

Three uncapped 15-second single-stream downloads with exponent 3 measured 231.1, 229.2 and 224.3 Mbps, with 0/46 ping misses. The same run's attempted 150 Mbps cap across six streams achieved only 46.6–48.9 Mbps. The sender slept much longer than requested, so exclude that portion from comparisons at 150 Mbps. Allowing the sender to catch up by up to 250 ms after delayed wakeups produced 147.1, 148.3 and 148.5 Mbps with 1/45 pings missed. Catch-up can make traffic bursty.

## Optional generic receive offload

With `rx_exp=3 extra_rx=0`, add `use_gro=1` at module load for the short-connection candidate. Default off. The driver feeds the frames decoded by mac80211 into per-CPU Linux GRO cells. The usual path calls ieee80211_rx_ni per packet. The GRO path serializes delivery to mac80211 and initializes and destroys the cells with the station interface. This is separate from over-the-air A-MPDU aggregation.

Two rounds used six simultaneous LAN downloads per trial and reversed the order of the two settings. Each cell below contains three separate 25-second runs in decimal Mbps. Short connections were replaced after 2 MiB. Both builds used the same GRO path. The second build removed the experimental list-only switch and left serialization off in the original path.

| Order | GRO | Sustained | Short connections |
|---|---|---|---|
| 1 | on | 234.4, 270.7, 239.8 | 236.2, 230.9, 228.0 |
| 2 | off | 254.4, 247.8, 255.8 | 185.7, 193.8, 197.9 |
| 3 | off | 278.3, 275.7, 269.1 | 196.3, 187.3, 201.3 |
| 4 | on | 247.9, 258.0, 251.1 | 223.4, 239.5, 237.0 |

All 24 transfers passed endpoint byte-count checks. During receiver activity the receiver missed 0/302 peer pings with GRO and 1/301 without it. Largest sample gap 1.009 s. Overall short mean 232.5 vs 193.7 Mbps (+20%), sustained 250.3 vs 263.5 Mbps (-5%). Host TCP counters during short transfers showed roughly 123–170 incoming segments per MB with GRO versus 661–692 without. These counters include background traffic. This supports reduced processing overhead but does not isolate the cause of the speed difference. Results are specific to these short workloads. Long runs, suspend and roaming remain untested.

Other experiments included transmit rate masks, 128 KiB VHT aggregation with 32 buffers, software crypto, list-only delivery, and advertising receive LDPC. None consistently beat the control on this link. The LDPC test confirmed the router responded to the capability, with the fraction of coded VHT frames going from approximately zero to nearly all. Keep these experiments out of the default build.

## Receive batching experiment

With `rx_batch=1`, the deferred handler can take 64 frames per pass.
The default is 32. The caller can still request a smaller budget. The
larger mode requests the same extra buffer reserve as `extra_rx=1`.
Chip-specific attach code may already post more buffers than either
setting requests. Neither switch changes the advertised aggregation limit.

For a queued burst of 38 frames, the larger budget permits one refill
and one pair of timestamp reads instead of two. A group seen over the air
may reach DMA in smaller pieces. A larger pass can also keep the driver
lock held longer and delay delivery to mac80211. No hardware speed or
stability result is available for this change.

For a controlled comparison use the same module with `rx_exp=3 extra_rx=1`,
keep GRO fixed and vary only `rx_batch`. Subtract two `ethtool -S` samples
from the same association. The counters cover the whole radio and reset
when the core comes up.

* `rx_dma_frames / rx_dma_polls` gives mean frames taken per receive pass
  before frame validation. `rx_dma_empty` counts passes that took none.
* `rx_dma_full` counts passes that reached the budget. This schedules a
  follow-up even when the queue just emptied. `rx_dma_over32` counts
  passes that actually used the larger budget.
* `tx_status_full / tx_status_polls` gives the fraction of transmit status
  passes that reached their separate limit, including during downloads.

Run `tests/rx-batch.sh` without hardware to check the deferred handler and
receive loop against a simulated FIFO. Short frames exercise disposal and
ordering. The test does not model radio timing or decode valid payloads.

## Receive interrupt coalescing

The first live trials found that fewer than 1% of receive passes used
the larger budget with ordinary interrupt settings. One paired run gave
192.3 Mbps at 64 frames and 185.4 at 32, with six missed peer pings in
each group. A separate initial control had two timed-out streams. The
budget alone has no clear speed advantage.

Set `rx_coalesce=1` to request a receive interrupt after 16 frames or
a timer expiry (timer field 160). The default stays at one frame.
This lets more packets reach GRO together. It also adds potential latency
for isolated packets. The driver requests at least 96 posted buffers
in this mode. The software pass limit remains independent.

Six concurrent LAN downloads, `rx_exp=3 extra_rx=1 use_gro=1 rx_batch=1`.
Each cell gives individual verified application rates in Mbps. The first
two rounds used experimental builds with selectable thresholds, the last
used the final boolean switch. Controls ran before and after the candidate
in the first two rounds.

| Trial length | Default interrupt setting | 16 frames |
|---|---|---|
| 12 s | 256.6, 214.4, 282.0 / 242.5, 230.1, 230.6 | 250.5, 269.5, 268.5 |
| 10 s | 235.4, 234.0 / 232.2, 144.1 | 263.1, 281.6 |
| 10 s | 206.7, 181.1 | 233.0, 250.7 |

Mean frames per receive pass rose from 2.8–4.7 to 11.3–12.4.
In the 12 s round, system plus interrupt CPU time over the monitoring
window fell from 26.5–26.9 to 22.5 ms per received MB. This host-wide
estimate includes other work. The final pair missed one peer ping per
setting. An intermediate build that omitted an unrelated GPIO field
copy gave 184.5 and 178.0 before a 253.9 and 227.2 control, then 235.6
and 241.9 afterwards. The copy was restored before the final trials.
Throughput varies substantially. These results support reduced receive
work but do not establish a sustained rate above the earlier best.

A 32-frame threshold averaged 235.4 Mbps. At 48 frames one trial failed
stream verification. Using the peer's minimum transmit spacing gave
234.3 and 279.8 Mbps alongside the second round. None of those experimental
settings was retained. These are short speed checks only.

## Diagnosing busy channels and transmit queues

The download receiver sends TCP acknowledgments through the best-effort
transmit FIFO. Two counters in `ethtool -S` measure how full that FIFO
is when the driver posts a new frame. Divide the change in
`tx_be_pending_sum` by the change in `tx_be_posts` for the average number
of outstanding descriptors seen by new posts, including each post itself.
This weights busy periods more heavily. A zero denominator means no sample.
The software counters reset on core startup.

The `cca_*` fields expose a cached snapshot of the first six hardware
counter words already read by the channel statistics code. Reading ethtool
does not trigger extra register reads. Use samples several seconds apart
on the same channel, without reassociation or a reset. Subtract modulo
2^32 and divide the delta for each busy category by the `cca_tsf` delta
in microseconds. Skip unchanged timestamps and intervals with discontinuities.
The counters can wrap in about 72 minutes.

* `cca_tx` and `cca_own` together form the driver's own-network busy time.
* `cca_other_a` and `cca_other_b` together form the other busy category.
* `cca_interference` is the firmware's interference estimate.

These fields describe the receiver's observations. They cannot identify
individual transmitters or distinguish all traffic on the two wireless hops.

In short LAN experiments, a larger advertised receive aggregate raised
the estimated mean group size from about 37 to 51. One combined trial
lost its association. A separate queue experiment experienced a local
disconnect during its control. Restricting the best-effort FIFO to
64 outstanding descriptors moved drops to the host queue. An experimental
DMA32 allocator removed the receive ring's software bounce buffers, but
download gains did not repeat consistently. None of those changes was
retained.

### TX protection experiments

The driver normally requests RTS/CTS for each outgoing aggregate. An
experiment honored mac80211's per-rate protection flags instead. We
switched between modes on the same association using six concurrent LAN
downloads per seven-second trial. Two rounds reversed the order, with
three trials per mode per round, using `rx_exp=3 extra_rx=1 rx_batch=1
rx_coalesce=1 use_gro=1`.

| Mode | First mean Mbps | Reverse mean Mbps | Median Mbps overall | Mean BE descriptors at post | Reported TX failures / packets |
|---|---:|---:|---:|---:|---:|
| Default | 133.4 | 131.5 | 145.1 | 88.2 | 812 / 60,107 |
| Per-rate protection | 147.2 | 124.7 | 138.0 | 73.3 | 1,538 / 67,067 |

All twelve transfers passed endpoint checks. The first round included
one slow run per mode (70.6 and 73.5 Mbps). For snapshots within those
runs, interference occupied about 14% and 20% of elapsed TSF respectively,
against 5–6% in the four faster trials. The counters do not establish
causation. In a separate six-trial comparison, allowing a 24 Mbps primary
RTS rate on eligible 80 MHz VHT traffic averaged 146.5 Mbps against 166.8
with the default. Neither experiment showed a repeatable throughput gain.
The original protection behavior remains in place.

## Combined stability check

The tested load settings were `rx_exp=3 extra_rx=1 rx_batch=1 rx_coalesce=1 use_gro=1`.
This later run used the default transmit policy. It checks the combination
without isolating the effect of each option.

All 22 LAN trials completed on one association, each requesting 45 seconds.
The historical workload matrix covered one and multiple streams, both
directions, mixed traffic, short connections, a marked download and
single-stream rate caps. A cap was an upper target, often above the rate
actually achieved. The three most demanding workloads ran three times each.

| Workload | Completed application rates in Mbps |
|---|---|
| Six sustained downloads | 162.6, 247.8, 194.8 |
| Six downloads reconnecting every 2 MiB | 169.5, 189.6, 206.7 |
| Three uploads and three downloads combined | 176.7, 194.9, 254.6 |

Endpoint totals agreed for all 2,158 TCP connections, covering
20,248,526,848 bytes. The check compared counts without hashing payloads.
No TCP workload error, carrier loss or watchdog recovery occurred during
the run. Thirteen of 994 peer pings missed their deadline under load.
The longest monitoring interval was 1.028 seconds rounded up. These
results cover the tested workloads only. Suspend, roaming and extended
uptime remain unverified.
