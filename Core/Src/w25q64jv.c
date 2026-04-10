#include "w25q64jv.h"
#include "w25qxx.h"

static bool s_ok;

bool W25Q64JV_Init(void)
{
  s_ok = W25qxx_Init();
  return s_ok;
}

uint32_t W25Q64JV_ReadJedecId(void)
{
  return W25qxx_ReadID();
}

bool W25Q64JV_SectorErase4K(uint32_t addr)
{
  if (!s_ok)
  {
    return false;
  }
  if (addr >= W25Q64JV_CAPACITY_BYTES)
  {
    return false;
  }
  if ((addr % W25Q64JV_SECTOR_SIZE) != 0u)
  {
    return false;
  }
  W25qxx_EraseSector(addr / W25Q64JV_SECTOR_SIZE);
  return true;
}

bool W25Q64JV_PageProgram(uint32_t addr, const uint8_t *data, uint16_t len)
{
  if (!s_ok || (data == NULL))
  {
    return false;
  }
  if ((len == 0u) || (len > W25Q64JV_PAGE_SIZE))
  {
    return false;
  }
  if (addr >= W25Q64JV_CAPACITY_BYTES)
  {
    return false;
  }
  if ((addr % W25Q64JV_PAGE_SIZE) != 0u)
  {
    return false;
  }
  if (((uint32_t)len + (addr & (W25Q64JV_PAGE_SIZE - 1u))) > W25Q64JV_PAGE_SIZE)
  {
    return false;
  }
  W25qxx_WritePage((uint8_t *)data, addr / W25Q64JV_PAGE_SIZE, 0u, len);
  return true;
}

void W25Q64JV_Read(uint8_t *buf, uint32_t addr, uint32_t len)
{
  if (!s_ok || (buf == NULL) || (len == 0u))
  {
    return;
  }
  if (addr >= W25Q64JV_CAPACITY_BYTES)
  {
    return;
  }
  if (len > W25Q64JV_CAPACITY_BYTES - addr)
  {
    len = W25Q64JV_CAPACITY_BYTES - addr;
  }
  W25qxx_ReadBytes(buf, addr, len);
}
