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
