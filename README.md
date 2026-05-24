# PMA-Sensor DPV Firmware

This project is the embedded firmware for the PMA-Sensor DPV (Differential Pulse Voltammetry) electrochemical readout system.

## Platform

- MCU: nRF52832
- SDK: nRF5 SDK 17.1.0
- SoftDevice: S132 v7.2.0
- IDE: Keil MDK
- Method: Differential Pulse Voltammetry (DPV)

## Electrode Scan Order

1. piR651
2. piR17458
3. piR20485

## Electrode Mapping

| Electrode | Signal | Feedback Resistor |
|---|---|---|
| piR651 | W1_OUT | 15 kOhm |
| piR17458 | W2_OUT | 150 kOhm |
| piR20485 | W3_OUT | 1.5 MOhm |

## Hardware Pin Configuration

| Function | nRF52832 Pin |
|---|---|
| WE_ADC (SAADC input) | P0.05 / AIN3 |
| TMUX_A0 | P0.06 |
| TMUX_EN | P0.07 |
| TMUX_A1 | P0.08 |
| UART_RXD | P0.09 |
| UART_TXD | P0.10 |
| DAC_SCL (MCP4725 I2C) | P0.25 |
| DAC_SDA (MCP4725 I2C) | P0.26 |

## Analog Front-End

- **DAC**: MCP4725 12-bit via I2C, V_DAC = E_target + 1.5 V
- **MUX**: TMUX1209 analog multiplexer for three-electrode selection
- **TIA**: MCP6034T-based transimpedance amplifier
- **Reference**: 1.5 V virtual ground
- **Potentiostat**: LMV612 / MCP6034T maintaining WE-RE target potential

## DPV Parameters

| Parameter | Value |
|---|---|
| Start potential | -0.2 V |
| End potential | 0.6 V |
| Step potential | 0.004 V |
| Pulse amplitude | 0.05 V |
| Pulse period | 500 ms |
| Pulse width | 200 ms |
| Quiet time | 20 s |
| Sample window | 20 ms (baseline and pulse) |
| Sample rate | 1 kHz (20 points per window) |
| Points per electrode | 201 |

## BLE Output Format

After completing all three electrode scans, the device uploads three result strings via BLE NUS Notify:

```
piR651,0.123456
piR17458,0.098210
piR20485,0.076330
```

- Each line: `electrode_name,peak_current_ua`
- Peak current unit: microamperes (uA)
- 6 decimal places
- Three separate Notify transmissions

## Operation

1. Power on the device
2. Connect via BLE (device name: "PMA-Sensor")
3. Send "START" via BLE UART (NUS) to trigger the DPV scan
4. Scan runs automatically: piR651 -> piR17458 -> piR20485 (approx. 6 minutes total)
5. Results are uploaded via BLE when complete

## Build

### Prerequisites

- Keil MDK 5 with ARM-ADS V5 (ARMCC) toolchain
- nRF5 SDK 17.1.0
- Nordic SoftDevice S132 v7.2.0 hex
- Nordic nRF_DeviceFamilyPack 8.x
- CMSIS 5.x

### Compilation

1. Open `firmware/PRJ/Multi_joint_inspection.uvprojx` in Keil MDK
2. Select target: `nRF52832_xxAA`
3. Build (F7) -- the project is pre-configured with all source files and include paths
4. Output: `firmware/PRJ/_build/nrf52832_xxaa.hex`

### Flash

1. Connect J-Link or compatible SWD debugger to the target board
2. Program the SoftDevice S132 v7.2.0 hex first (if not already present)
3. Program `nrf52832_xxaa.hex`
4. The device advertises as "PMA-Sensor" over BLE

### Required SoftDevice

SoftDevice S132 v7.2.0 must be flashed before the application. The SoftDevice hex is included in the nRF5 SDK at:
`components/softdevice/s132/hex/s132_nrf52_7.2.0_softdevice.hex`

### Key Compilation Flags

- `NRF52832_XXAA` -- target MCU variant
- `SOFTDEVICE_PRESENT` -- BLE SoftDevice enabled
- `S132` -- SoftDevice variant
- `NRF_SD_BLE_API_VERSION=7` -- BLE API version
- `BOARD_PCA10040` -- base board definition

## Project Structure

```
firmware/
├── USER/
│   ├── main.c                  # Main application with BLE + DPV flow
│   └── config/
│       └── pma_board.h         # Unified hardware configuration
├── HARDWARE/
│   ├── DAC/                    # MCP4725 I2C driver
│   ├── ADC/                    # nRF52832 SAADC driver
│   ├── Regulation/             # TMUX1209 + legacy MUX control
│   ├── DPV/                    # DPV scan logic
│   ├── calibration/            # Calibration parameter management
│   ├── current_convert/        # TIA current conversion (uV -> uA)
│   ├── BLE/                    # BLE NUS result upload
│   ├── CV/, SWV/, NPV/, OCP/, i_t/
│   └── ...
├── PRJ/
│   └── Multi_joint_inspection.uvprojx
└── LIB/                        # nRF5 SDK components
```
