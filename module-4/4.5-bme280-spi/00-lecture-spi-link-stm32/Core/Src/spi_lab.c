#include "spi_lab.h"
#include <stdint.h>
#include <string.h>

extern SPI_HandleTypeDef hspi1;

#define FRAME_LEN 6

static uint8_t tx_frame[FRAME_LEN];
static uint8_t rx_frame[FRAME_LEN];
static volatile uint8_t complete = 0;
static volatile uint8_t fault = 0;
static uint8_t last_seq = 0;
static uint8_t last_value = 0;
static uint8_t last_status = 0; // 0=boot/no response yet, 1=valid, 2=bad frame

static uint8_t checksum(const uint8_t *p) {
    return (uint8_t)(p[0] ^ p[1] ^ p[2] ^ p[3]);
}

static void make_response(void) {
    tx_frame[0] = 0x5A;
    tx_frame[1] = last_status;
    tx_frame[2] = last_seq;
    tx_frame[3] = last_value;
    tx_frame[4] = checksum(tx_frame);
    tx_frame[5] = 0xA5;
}

static void arm_next(void) {
    // READY must remain low while transmit buffers and HAL are being prepared.
    memset(rx_frame, 0, sizeof rx_frame);
    make_response();
    if (HAL_SPI_TransmitReceive_IT(&hspi1, tx_frame, rx_frame, FRAME_LEN) == HAL_OK) {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);
    } else {
        fault = 1;
    }
}

void spi_lab_start(void) {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);
    make_response();
    arm_next();
}

void spi_lab_poll(void) {
    if (fault) {
        while(1){}
    }
    if (!complete) return;
    complete = 0;

    if (rx_frame[0] == 0xA5 && rx_frame[1] == 0x01 &&
        rx_frame[4] == checksum(rx_frame) && rx_frame[5] == 0x5A) {
        last_seq = rx_frame[2];
        last_value = rx_frame[3];
        last_status = 1;
    } else {
        last_seq = rx_frame[2];
        last_value = 0;
        last_status = 2;
    }
    arm_next();
}

void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi) {
    if (hspi->Instance != SPI1) return;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);
    complete = 1;
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi) {
    if (hspi->Instance != SPI1) return;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);
    fault = 1;
}
