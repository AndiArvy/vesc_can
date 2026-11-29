/* VESC bxCAN status decoder. Copyright (c) 2023 AndiArvy. */
#ifndef INC_VESC_CAN_H_
#define INC_VESC_CAN_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifndef VESC_CAN_HAL_HEADER
#define VESC_CAN_HAL_HEADER "stm32f4xx_hal.h"
#endif
#include VESC_CAN_HAL_HEADER

#ifdef __cplusplus
extern "C" {
#endif

#define VESC_CAN_STATUS_1 0x09U
#define VESC_CAN_STATUS_2 0x0eU
#define VESC_CAN_STATUS_3 0x0fU
#define VESC_CAN_STATUS_4 0x10U
#define VESC_CAN_STATUS_5 0x1bU

#define STATUS1 VESC_CAN_STATUS_1
#define STATUS2 VESC_CAN_STATUS_2
#define STATUS3 VESC_CAN_STATUS_3
#define STATUS4 VESC_CAN_STATUS_4
#define STATUS5 VESC_CAN_STATUS_5

typedef struct {
    uint32_t id;
    int32_t rpm; /* Signed electrical RPM. */
    float current;
    float duty;
    float AH;
    float AH_charged;
    float WH;
    float WH_charged;
    float temp_fet;
    float temp_motor;
    float current_in;
    float pid;
    int32_t tacho; /* Signed raw tachometer count. */
    float vin;
} ESC_S;

/* Update only the fields present in a valid frame for esc->id. */
bool VESC_CAN_Decode(ESC_S *esc, const CAN_RxHeaderTypeDef *header,
                     const uint8_t *data, size_t length);

/* Legacy helper and diagnostics for the most recent successful FIFO read. */
extern CAN_RxHeaderTypeDef RxHeader;
extern uint8_t RxData[8];
extern uint8_t EscId;
extern uint8_t EscStt;
void get_esc_value(CAN_HandleTypeDef *hcan, uint32_t RxFifo, ESC_S *escval);

#ifdef __cplusplus
}
#endif
#endif
