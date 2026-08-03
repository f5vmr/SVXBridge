SVXBridge
====


The SVXBridge program can be used to bridge **SVXLink** and **MMDVM-Multi** directly, so that one FM repeater channel controlled by SVXlink can be transmitted and received in parallel with DMR, YSF, D-Star etc. using a single I/Q radio. 

SVXLink must be configured with a card sample rate of 48000 and the [Rx1] and [Tx1] config sections must use UDP as audio device.

Multiple SVXBridge processes can be used to transmit and receive more than one SVXlink FM channels at the same time. To use this multiple channel functionality, change the MMDVM-Multi remote and local port to map for each channel, change the SVXLink UDP audio ports for each RF channel, start multiple **svxlink** programs in parallel and then start multiple SVXBridge program instances for each channel. With the default config values, SVXBridge will link channel 5 of MMDVM-Multi with one SVXLink program instance.



Requirements
====

- cmake
- LiquidDSP

Installing build dependencies on Debian Trixie: 

```
$ sudo apt-get install build-essential cmake libliquid-dev libliquid1
```


Building the software
====

```
$ git clone https://codeberg.org/qradiolink/SVXBridge
$ cd SVXBridge/
$ git checkout master
$ mkdir -p build
$ cd build/
$ cmake ..
$ make -j4
```


Running
====


Adjust RxGain between 500 and 2000 and TxGain between 1 and 20 in SVXBridge.ini for normal audio levels; these values also depend on the SymbolDeviation setting in MMDVM-Multi

Select which channel of MMDVM-Multi is used by setting ModemPort to the corresponding value

Adjust SVX ports as needed


```
$ ./SVXBridge ../SVXBridge.ini
```

SVXLink config values for [Rx1] and [Tx1]:

```
[Rx1]
TYPE=Local
RX_ID=
AUDIO_DEV=udp:127.0.0.1:4937
AUDIO_CHANNEL=0
AUDIO_DEV_KEEP_OPEN=0
SQL_DET=CTCSS
SQL_START_DELAY=20
SQL_DELAY=500
SQL_HANGTIME=20
SQL_TIMEOUT=600
VOX_FILTER_DEPTH=10
VOX_THRESH=10000
CTCSS_MODE=2
CTCSS_FQ=103.5
SIGLEV_DET=NOISE
SIGLEV_SLOPE=1
SIGLEV_OFFSET=0
SIGLEV_OPEN_THRESH=30
SIGLEV_CLOSE_THRESH=10
DEEMPHASIS=1

```

```
[Tx1]
TYPE=Local
AUDIO_DEV=udp:127.0.0.1:4938
AUDIO_CHANNEL=0
AUDIO_DEV_KEEP_OPEN=0
PTT_TYPE=NONE
TIMEOUT=1800
TX_DELAY=0
CTCSS_FQ=103.5
CTCSS_LEVEL=9
PREEMPHASIS=1
```


License
====

This software is licenced under the GPL v2 and is primarily intended for amateur and educational use.

The program uses code from the MMDVM project, copyright by Jonathan Naylor G4KLX and others.
