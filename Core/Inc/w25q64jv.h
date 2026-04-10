#ifndef W25Q64JV_H
#define W25Q64JV_H

#include <stdbool.h>
#include <stdint.h>

/* Winbond W25Q64JV (64Mbit / 8MB) — JEDEC 9Fh: Manufacturer EFh, Memory 40h, Capacity 17h */
#define W25Q64JV_JEDEC_ID           0xEF4017u
#define W25Q64JV_PAGE_SIZE          256u
#define W25Q64JV_SECTOR_SIZE        4096u
#define W25Q64JV_BLOCK64K_SIZE      (64u * 1024u)
#define W25Q64JV_CAPACITY_BYTES     (8u * 1024u * 1024u)

/*
 * w25qxx(Nima)는 FreeRTOS=1일 때 내부에서 osDelay를 쓰므로,
 * W25Q64JV_Init()은 스케줄러 시작 후 태스크 컨텍스트에서만 호출할 것.
 */
bool     W25Q64JV_Init(void);
uint32_t W25Q64JV_ReadJedecId(void);

/* 4KB 섹터 지우기. addr는 4096 정렬 필수. 선행 Erase 없이 Page Program만 하면 안 됨. */
bool W25Q64JV_SectorErase4K(uint32_t addr);

/*
 * 페이지 프로그램 (최대 256B). addr는 256 정렬.
 * len은 1..256, (addr+len)이 다음 페이지를 넘으면 안 됨.
 */
bool W25Q64JV_PageProgram(uint32_t addr, const uint8_t *data, uint16_t len);

void W25Q64JV_Read(uint8_t *buf, uint32_t addr, uint32_t len);

#endif
