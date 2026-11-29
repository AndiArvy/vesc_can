# VESC CAN Telemetry for STM32

[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE) ![HAL bxCAN](https://img.shields.io/badge/STM32-HAL%20bxCAN-1769aa) [![Sponsor AndiArvy](https://img.shields.io/badge/GitHub%20Sponsors-AndiArvy-ea4aaa?logo=githubsponsors)](https://github.com/sponsors/AndiArvy)

Decode VESC status messages 1–5 received as extended classic CAN data frames. The library updates only the fields carried by each valid frame and supports negative values such as reverse electrical RPM and regenerative current.

## Hardware and installation

1. Compile `vesc_can.c` and add this directory to the include path.
2. Enable the STM32 HAL bxCAN module. The default header is `stm32f4xx_hal.h`. Define `VESC_CAN_HAL_HEADER` as a quoted HAL header for another bxCAN-equipped series.
3. Connect MCU CAN TX/RX to a CAN transceiver and join CANH, CANL, and a common reference to the bus. Match the VESC and MCU bitrate and terminate both ends of the bus as required by the network.
4. Enable the desired CAN status broadcasts and verify the controller ID in VESC Tool. Configure an STM32 CAN filter to accept the matching extended IDs into your selected FIFO. Call `HAL_CAN_Start()` and enable the corresponding RX-pending notification. [VESC CAN protocol and status layout](https://github.com/vedderb/bldc/blob/master/documentation/comm_can.md)

## Route the receive FIFO

```c
#include "vesc_can.h"

extern CAN_HandleTypeDef hcan1;
static ESC_S motor = { .id = 42 };

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    if (hcan != &hcan1) {
        return;
    }

    CAN_RxHeaderTypeDef header;
    uint8_t payload[8];
    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &header, payload) == HAL_OK) {
        (void)VESC_CAN_Decode(&motor, &header, payload, sizeof(payload));
    }
}
```

For several controllers, read each FIFO frame once and route it to the matching `ESC_S` using the low eight bits of `header.ExtId`. The remaining bits encode the status type. Use the same application-level locking or message-passing scheme you use for other IRQ-produced data.

| Status | ID | Result fields and units |
| --- | --- | --- |
| 1 | `0x09` | Electrical `rpm`, motor `current` in A, and `duty` as a fraction |
| 2 | `0x0E` | `AH` and `AH_charged` in amp-hours |
| 3 | `0x0F` | `WH` and `WH_charged` in watt-hours |
| 4 | `0x10` | `temp_fet` and `temp_motor` in °C, `current_in` in A, and `pid` position in degrees |
| 5 | `0x1B` | Raw `tacho` count and `vin` in V |

`VESC_CAN_Decode()` rejects short frames, remote frames, standard IDs, unsupported status codes, and controller ID mismatches. Status 5 requires at least six payload bytes. The result is cumulative, so it can contain values from several different frames. Track freshness per status type where needed.

`get_esc_value()` is the original single-frame FIFO helper. `RxHeader`, `RxData`, `EscId`, and `EscStt` describe the latest successful FIFO read. `rpm` and `tacho` are now signed 32-bit integers. Recompile the application and update any formatting or serialization that used the old types.

## Sponsorship and license

Support maintenance through [GitHub Sponsors](https://github.com/sponsors/AndiArvy). The source is available under the [MIT license](LICENSE).
