/* VESC bxCAN status decoder. Copyright (c) 2023 AndiArvy. */
#include "vesc_can.h"
#include <string.h>

CAN_RxHeaderTypeDef RxHeader;
uint8_t RxData[8];
uint8_t EscId;
uint8_t EscStt;

static int16_t signed_be16(const uint8_t *data)
{
    uint16_t bits = (uint16_t)(((uint16_t)data[0] << 8) | data[1]);
    return (int16_t)((int32_t)bits - ((bits & 0x8000U) != 0U ? 65536 : 0));
}

static int32_t signed_be32(const uint8_t *data)
{
    uint32_t bits = ((uint32_t)data[0] << 24) | ((uint32_t)data[1] << 16) |
                    ((uint32_t)data[2] << 8) | data[3];
    const uint32_t sign = UINT32_C(0x80000000);
    return (int32_t)(bits & (sign - 1U)) + ((bits & sign) != 0U ? INT32_MIN : 0);
}

bool VESC_CAN_Decode(ESC_S *esc, const CAN_RxHeaderTypeDef *header,
                     const uint8_t *data, size_t length)
{
    if (esc == NULL || header == NULL || data == NULL ||
        header->IDE != CAN_ID_EXT || header->RTR != CAN_RTR_DATA ||
        (header->ExtId & 0xffU) != esc->id ||
        header->DLC > 8U || length < header->DLC) {
        return false;
    }

    uint32_t status = header->ExtId >> 8;
    if (header->DLC < (status == VESC_CAN_STATUS_5 ? 6U : 8U)) {
        return false;
    }

    switch (status) {
    case VESC_CAN_STATUS_1:
        esc->rpm = signed_be32(data);
        esc->current = (float)signed_be16(data + 4) * 0.1f;
        esc->duty = (float)signed_be16(data + 6) * 0.001f;
        return true;
    case VESC_CAN_STATUS_2:
        esc->AH = (float)signed_be32(data) * 0.0001f;
        esc->AH_charged = (float)signed_be32(data + 4) * 0.0001f;
        return true;
    case VESC_CAN_STATUS_3:
        esc->WH = (float)signed_be32(data) * 0.0001f;
        esc->WH_charged = (float)signed_be32(data + 4) * 0.0001f;
        return true;
    case VESC_CAN_STATUS_4:
        esc->temp_fet = (float)signed_be16(data) * 0.1f;
        esc->temp_motor = (float)signed_be16(data + 2) * 0.1f;
        esc->current_in = (float)signed_be16(data + 4) * 0.1f;
        esc->pid = (float)signed_be16(data + 6) * 0.02f;
        return true;
    case VESC_CAN_STATUS_5:
        esc->tacho = signed_be32(data);
        esc->vin = (float)signed_be16(data + 4) * 0.1f;
        return true;
    default:
        return false;
    }
}

void get_esc_value(CAN_HandleTypeDef *hcan, uint32_t RxFifo, ESC_S *escval)
{
    CAN_RxHeaderTypeDef header;
    uint8_t data[8] = {0};
    if (hcan == NULL || escval == NULL ||
        HAL_CAN_GetRxMessage(hcan, RxFifo, &header, data) != HAL_OK) {
        return;
    }

    RxHeader = header;
    memcpy(RxData, data, sizeof(RxData));
    EscId = (uint8_t)header.ExtId;
    EscStt = (uint8_t)(header.ExtId >> 8);
    (void)VESC_CAN_Decode(escval, &header, data, sizeof(data));
}
