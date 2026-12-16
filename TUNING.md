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
