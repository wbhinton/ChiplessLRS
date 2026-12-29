# Test of the ExpressLRS link rules

Checks `main/targets/esp32s3/elrs_link.c` on a computer, for ExpressLRS 3.x and 4.x: hop sequence,
packet CRC, sync packets, channels in both switch modes and link statistics. It also damages each bit
of each packet and expects a rejection. It needs Python and a C compiler, but no ESP-IDF and no board:

```
python run.py gcc
```

`vectors/elrs3.txt` and `elrs4.txt` were made by the unmodified packet code of ExpressLRS 3.5.5 and
4.1.0. `vectors/generate.cpp` and `stubs.cpp` print them when built with `-DV=3` or `-DV=4`, `-DUNIT_TEST=1
-DTARGET_NATIVE -DPROGMEM= -DRADIO_SX128X -DRegulatory_Domain_ISM_2400` (3.5.5 also needs `-DTARGET_TX`),
`include`, `test/mocks` and all folders of `lib` as include paths, `-fpermissive`, and `OTA.cpp`,
`crc.cpp`, `random.cpp` and `FHSS.cpp` of that version.
