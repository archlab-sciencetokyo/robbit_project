# robbit-tang

[日本語版はこちら / Read this document in Japanese](./README_ja.md)

**robbit-tang** is an accessible two-wheeled self-balancing robot that uses an
FPGA.

It is developed using the open-source **CFU Proving Ground** development
environment and a **Tang Nano 20K** FPGA board.

For details about **CFU Proving Ground**, see
[archlab-sciencetokyo/CFU-Proving-Ground (gowin branch)](https://github.com/archlab-sciencetokyo/CFU-Proving-Ground/tree/gowin).

- Recommended OS: **Ubuntu Linux**
- FPGA development tool: **Gowin EDA** (version used in the paper: **v1.9.12.02**)

<table>
    <tr>
        <td><img src="setting/image/bcar-structure-front.JPG" alt="Front view of robbit-tang" width="200"></td>
        <td><img src="setting/image/bcar-structure-side.JPG" alt="Side view of robbit-tang" width="200"></td>
    </tr>
</table>

---

## Components

The following components are used to assemble robbit-tang. Prices other than
the FPGA board are as of August 2025 and are listed in Japanese yen.
The vendor and price of the Tang Nano 20K are not yet listed.

| Vendor | Product | URL | Total | Quantity | Unit Price |
|:---|:---|:---|---:|---:|---:|
| — | Sipeed Tang Nano 20K | — | — | 1 | — |
| Amazon | MPU-6050 3-axis accelerometer and gyroscope module | <https://www.amazon.co.jp/gp/product/B0DL5D5V4B/> | 1,949 | 6 | 325 |
| Amazon | Tamiya Educational Construction Series No. 188 Mini Motor Multi-Ratio Gearbox (8-Speed), 70188 | <https://www.amazon.co.jp/gp/product/B002R0DQCK/> | 632 | 1 | 632 |
| Amazon | Tamiya Educational Construction Series No. 193 Slim Tire Set (36/55 mm Diameter), 70193 | <https://www.amazon.co.jp/gp/product/B003YORNNG/> | 528 | 1 | 528 |
| Amazon | Tamiya Educational Construction Series No. 157 Universal Plate Set (2 Pieces), 70157 | <https://www.amazon.co.jp/dp/B001VZHRXG/> | 660 | 4 | 165 |
| Amazon | TB6612FNG Dual DC Motor Driver Module | <https://www.amazon.co.jp/dp/B0F2949HQR/> | 998 | 3 | 333 |
| Amazon | SPI Full-Color TFT LCD | <https://www.amazon.co.jp/dp/B0F2HLG88G/> | 1,999 | 2 | 1,000 |
| Amazon | EEMB 3.7 V 820 mAh Rechargeable Lithium-Ion Battery, 653042 | <https://www.amazon.co.jp/gp/product/B08D6B3PC4/> | 2,499 | 4 | 625 |
| Amazon | TP4056 USB Type-C Lithium Battery Charger Module | <https://www.amazon.co.jp/dp/B0C8HNLM29/> | 525 | 3 | 175 |

## Development Workflow

The intended robbit-tang development workflow is:

1. Assemble robbit-tang.
2. Program the device (generate the bitstream and binary, then configure it).
3. Verify its operation.
4. Tune the parameters.

When developing robbit-tang using this workflow, refer to
[**robbit-tang_manual_en.pdf**](./setting/manual/robbit-tang_manual_en.pdf) and
[**robbit-tang_system_en.pdf**](./setting/manual/robbit-tang_system_en.pdf) in
the `setting/manual` directory.

We recommend starting with the assembly and operation-verification procedures
in **robbit-tang_manual_en.pdf**. After verifying that the robot operates correctly,
use **robbit-tang_system_en.pdf** as a reference while tuning the parameters.

- [robbit-tang_manual_en.pdf](./setting/manual/robbit-tang_manual_en.pdf): Assembly and
  development procedures for robbit-tang
- [robbit-tang_system_en.pdf](./setting/manual/robbit-tang_system_en.pdf):
  Control methods implemented in robbit-tang

### Building and Programming

Run the following command in the `robbit-tang` directory.

```bash
make init
```

Then run the following commands in the `robbit-tang/CFU-Proving-Ground`
directory. Set the Gowin EDA and RISC-V toolchain paths for your environment.

```bash
make prog
make bit
make conf
```

The generated bitstream is `CFU-Proving-Ground/build/main.fs`.
Do not use `bitstream/main.bit` for robbit-tang.
After editing `setting/new_files`, run `make init` or `make update` in the
`robbit-tang` directory to copy the updated files.
The update stops if `setting/patches` has changed or the patched sections
have been edited directly. Save any changes you need, then run `make reset`
followed by `make init` in the `robbit-tang` directory.
`make reset` discards edits to tracked files in the submodule and removes
build outputs, so save your edits first.

### Button Operation

After 20 ms of debouncing, the first confirmed press starts a 50 ms window.
If both buttons are down together within this window, a two-button event is
reported. Otherwise, the first button is reported as a single-button event
when the window expires.
The event remains latched until software clears it. Both buttons must also
be released before another press is accepted, so holding a button triggers
only one operation.
Adjust `BUTTON_CHORD_WINDOW_MS` in `setting/new_files/robbit.v` to change the window.

## Memory Map

| Address | Description |
|---|---|
| `0x00000000`–`0x00003FFF` | 16 KiB instruction memory |
| `0x10000000`–`0x10003FFF` | 16 KiB data memory |
| `0x20000000`–`0x2000FFFF` | 65,536 pixels × 3 bits video memory (24 KiB) |
| `0x30000000` | IMU acceleration Y, X |
| `0x30000004` | IMU angular velocity X, acceleration Z |
| `0x30000008` | IMU angular velocity Z, Y |
| `0x30000010` | 100 kHz timer clock |
| `0x30000040` | Motor control with PWM |
| `0x30000044` | Latched button press events |
| `0x30000048` | Button event clear (write-one-to-clear) |
| `0x40000000` | Performance counter control (0: reset, 1: start, 2: stop) |
| `0x40000004` | `mcycle` |
| `0x40000008` | `mcycleh` |
| `0x80000000` | `tohost` (for simulation) |

## Version History

### Version 1.0

- October 31, 2025: Released version 1.0
